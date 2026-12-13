# 第 5 篇：真实服务里的线程、小结、练习和自测

上一篇：[任务队列、线程池和取回结果](4-tasks.md)

## 1. 真实服务的多个线程从哪里来？

前四篇的线程都是你亲手写 `std::thread` 创建的。打开 Hector 的服务端代码找 `std::thread`，在处理请求的路径上却一个也找不到。那它的并发从哪里来？

### 线程是网络框架创建的

Hector 用 gRPC 这个网络框架收发请求。看 `src/server/hector_service.cpp` 的 `StartServer`，和线程有关的只有两句。

```cpp
builder.RegisterService(&service);
std::unique_ptr<grpc::Server> server = builder.BuildAndStart();
```

`RegisterService` 把一个服务对象登记给框架，`BuildAndStart` 启动服务器。从这一刻起，gRPC 在内部维护一组线程。每来一个请求，框架从中挑一个线程，由它调用服务对象上对应的成员函数，比如同一个文件里的 `HectorServiceImpl::Search`。

这意味着一件容易忽略的事：**`HectorServiceImpl` 只有一个对象，它的成员函数却可能同时被很多个线程调用。** 你写的处理函数里没有出现 `std::thread`，但它就是运行在多线程里的。服务对象碰到的每一份共享数据，都要回答「两个请求同时到来时会怎样」。

Infinity 的做法更显式一些。`src/network/thrift_server_impl.cpp` 里先用 `ThreadManager::newSimpleThreadManager(pool_size)` 创建一个固定大小的线程池，再把它交给 `TThreadPoolServer`。道理相同：线程由网络层创建，你的代码被它们调用。

### Hector 怎样让这些线程不打架：一个写者，多个读者

Hector 的规则写在两处注释里。`src/core/core.cppm` 的 `Engine` 类上方写着「所有 DDL 与 DML 在写互斥锁内串行执行」和「读操作……可以与写操作并发」；`src/core/table.cppm` 的 `Table` 类上方写着写操作「只能由同一时刻的单个写者调用」，读操作「可与写者和其他读者并发」。这种安排叫**单写者、多读者**。

| 谁 | 怎样进入 | 用到本章的什么 |
| --- | --- | --- |
| 写请求（插入、更新、删除、建表） | `Engine::Insert` 等函数第一句就是 `std::lock_guard<std::mutex> lock(write_mu_);`，所以任何时刻最多一个写者。 | 第 2 篇的互斥锁 |
| 读请求（查询） | 不拿写锁。`Table::Search` 开头读一次原子的已发布行数，只看这个范围内的行。 | 第 3 篇的发布计数 |
| 读请求取索引 | 在 `index_mu_` 的读锁里复制图索引的共享指针，锁外搜索。 | 第 2 篇的「锁里只换指针」 |
| 重建索引 | 锁外建好新图，写锁里 `swap`。 | 同上 |

为什么选单写者？因为它把最难的问题消掉了。有两个写者时，它们要争日志的顺序、争行号、争主键表，每一处都要仔细协调。只有一个写者时，写路径上的数据结构只要对「一个写、多个读」安全就行，这正是第 3 篇 `published.cpp` 的三个前提。代价是写入不能并行，对一个读多写少的检索系统来说，这笔交易划算。

### 一次写入的完整时间线

把第 9 章的日志和本章的发布合在一起，Hector 处理一次插入（`src/core/engine_impl.cpp` 的 `Engine::DoWriteRows`）是下面这样的。右边一列是同一时间到来的一次查询能看到什么。

| 步骤 | 写线程做什么 | 对应的函数 | 此刻开始的查询能看到新行吗？ |
| ---: | --- | --- | --- |
| 1 | 拿写锁。 | `Engine::Insert` | 看不到。 |
| 2 | 检查这批数据合不合法，不改任何东西。 | `PrepareInsert` | 看不到。 |
| 3 | 追加日志并同步到设备。 | `LogOnline` | 看不到。 |
| 4 | 把各列的值写进内存。 | `ApplyInsert` | 看不到。行已经在内存里，但行数还没公布。 |
| 5 | 公布新的行数（`release`）。 | `Table::Publish` | 看得到。 |
| 6 | 放开写锁，回复客户端。 | | 看得到。 |

第 4 步和第 5 步之间，新行已经写进了内存，查询却看不到它。Hector 的测试 `tests/core/table_write_test.cpp` 里有一个 `ApplyWithoutPublishIsInvisible`，测的就是这一点。

### Infinity：每个线程一条自己的队列

Infinity 把一条查询拆成很多小任务，交给一个任务调度器。`src/scheduler/task_scheduler_impl.cpp` 的 `TaskScheduler::Init` 里有一个循环，给每个工作线程做三件事：创建一条属于它的任务队列 `FragmentTaskBlockQueue`，创建线程去执行 `WorkerLoop`，再用 `ThreadUtil::pin` 把线程固定到一个处理器核心上。分配任务的 `ScheduleTask` 只有两句：给这个线程的负载计数加一，把任务放进**它的**队列。

```cpp
void TaskScheduler::ScheduleTask(FragmentTask *task, u64 worker_id) {
    ++worker_workloads_[worker_id];
    worker_array_[worker_id].queue_->Enqueue(task);
}
```

对比第 4 篇的 `Pool`：那里所有线程共用一条队列。每个线程一条队列的好处是线程之间不抢同一把队列锁；固定到核心上的好处是线程不会被操作系统挪来挪去，处理器缓存里的数据还用得上。负载计数 `worker_workloads_` 是一个原子整数的数组，调度时用它挑一个不太忙的线程。

> 📝 **工程经验**：读一个陌生服务的并发设计，不要从找锁开始，先回答三个问题。第一，线程是谁创建的，一共有几种线程？第二，哪些数据会被不止一种线程碰到？第三，对每一份这样的数据，工程用的是哪种办法：一把锁、单写者加发布、每个线程一份、还是建好以后不再修改？Hector 把答案写在了类的注释里（`core.cppm` 和 `table.cppm`），这是好习惯。没有这种注释的工程，可以从它的并发测试反推，比如 Hector 的 `tests/core/engine_test.cpp` 里名字带 `Concurrent` 的几个测试，名字本身就是规则：`ConcurrentWritersAreSerialized`（并发的写者被串行化）。

## 2. 读真实工程

路径相对于两个仓库的根目录，核对的版本和下载办法见 [Hector 源码导读](../source-guide/Hector.md)和 [Infinity 源码导读](../source-guide/Infinity.md)。行号可能随版本变化，请用函数名搜索。

| 读什么 | 在哪里 | 带着什么问题读 |
| --- | --- | --- |
| 写锁 | Hector `src/core/engine_impl.cpp`，搜索 `write_mu_` | 哪些函数拿了这把锁？有没有哪个读操作拿了它？ |
| 发布与读取 | Hector `src/core/table_impl.cpp` 的 `Table::Publish` 和 `Table::Search` | `release` 和 `acquire` 各在哪一句？行数和删除标记谁先谁后？ |
| 锁里只换指针 | Hector `src/core/snapshot_impl.cpp` 的 `Table::RebuildDeleted` | 耗时的重建在锁里还是锁外？ |
| 并行建图 | Hector `src/index/hnsw/hnsw_impl.cpp` 的 `HnswIndex::Build` | 线程怎样领任务？和 `s08_schedule` 差在哪里？ |
| 阻塞队列 | Infinity `src/common/blocking_queue.cppm` | 每个 `wait` 的条件是什么？ |
| 只启动一次 | Infinity `src/storage/wal/wal_manager_impl.cpp` 的 `WalManager::Stop` | 比较并交换失败时它做了什么？ |
| 任务调度 | Infinity `src/scheduler/task_scheduler_impl.cpp` 的 `Init`、`UnInit` | 停机时怎样让每个线程退出？ |

## 3. 本章小结

| 要点 | 掌握程度 |
| --- | --- |
| 两个线程访问同一个普通变量，至少一个在写，又没有协调，就是数据竞争，程序行为没有保证。 | 必须掌握 |
| `std::thread` 对象销毁之前必须 `join`，否则程序被终止。`std::jthread` 在析构时自动 `join`。 | 必须掌握 |
| 线程里的 lambda 按引用捕获之前，先确认变量活得比线程久。 | 必须掌握 |
| 互斥锁让临界区轮流执行。用 `std::lock_guard` 加锁，解锁交给析构函数。锁保护的是数据。 | 必须掌握 |
| 条件变量的 `wait` 永远带条件，条件在锁里检查。这样不怕丢失通知和虚假唤醒。 | 必须掌握 |
| 用 `-fsanitize=thread` 构建并运行，能找出数据竞争。结果恰好正确不等于程序正确。 | 必须掌握 |
| 原子变量把「读、改、写」合成一步。拆成 `load` 加 `store` 两句就不是一步了。 | 必须掌握 |
| 同时拿两把锁可能死锁。用 `std::scoped_lock` 一次拿齐，或者约定固定顺序。 | 理解即可 |
| 读写锁允许多个读者并发。耗时的事在锁外做，锁里只复制或替换共享指针。 | 理解即可 |
| 「先写数据，再发布计数」要求单写者、位置预留、已发布的不再改。`release` 配 `acquire`。 | 理解即可 |
| 线程池由队列、锁、条件变量、关闭标记和工作线程组成，停机时通知全部线程再逐个 `join`。 | 理解即可 |
| `relaxed` 等内存序的精确规则，比较并交换的 `weak` 版本。 | 第一遍可以跳过 |

## 4. 动手练习

每做完一道，把改动的文件恢复原样。新写的程序放在项目之外的目录里，用 `c++ -std=c++20 -g -fsanitize=thread 文件名.cpp` 编译，这样写错时能立刻知道。

1. **修好 `race.cpp`，两种办法各做一遍。** 把 `errors/race.cpp` 复制出来，第一遍用 `std::mutex`，第二遍把 `rows` 改成 `std::atomic<int>`。验收：两个版本都打印 `rows=2000000 expected=2000000`，线程检查器没有报告。
2. **给队列加上容量。** 以 `tasks/drain.cpp` 为基础，规定队列最多放 2 个任务，生产者放 5 个任务（编号 1 到 5）。队列满时生产者要等。提示：再加一个条件变量，消费者每取走一个就通知它。验收：依次打印 `task=1` 到 `task=5`，最后打印 `stopped`，线程检查器没有报告。
3. **让线程池返回结果。** 给 `tasks/pool.cpp` 的 `Pool` 加一个成员函数 `std::future<int> submit_value(std::function<int()> work)`。提示：在函数里创建 `std::promise<int>`，用 `std::make_shared` 包起来（因为 `std::function` 要求可复制），提交一个任务去执行 `work` 并 `set_value`。验收：`pool.submit_value([] { return 3 * 3 + 4 * 4; }).get()` 得到 25。
4. **两个线程同时启动，只成功一次。** 写一个类 `Service`，成员函数 `bool start()` 第一次调用返回 `true`，以后都返回 `false`。起 8 个线程同时调用它，统计返回 `true` 的个数。验收：打印 `started=1`，连续运行 20 次都是 1。

## 5. 自测题

**第 1 题。** 下面的程序有什么问题？怎样改？

```cpp
int main() {
    int total = 0;
    std::thread worker([&total] { total = 42; });
    std::cout << total << '\n';
    worker.join();
}
```

<details>
<summary>答案</summary>

主线程读 `total` 时，工作线程可能正在写它，两者没有先后关系，这是数据竞争。把 `worker.join();` 挪到打印之前就对了：`join` 返回以后工作线程已经结束。

</details>

**第 2 题。** 把 `available.wait(lock, [&] { return !tasks.empty(); });` 改成 `available.wait(lock);`，在什么情况下程序会永远卡住？

<details>
<summary>答案</summary>

生产者在消费者开始等待之前就放好了任务并发出通知。通知不会保存，消费者之后再等，就再也等不到了。带条件的写法会先检查队列，发现有任务就不睡。`s08_wakeup` 演示的就是这种情况。

</details>

**第 3 题。** `std::atomic<int> n{0};` 两个线程各执行一百万次 `n.store(n.load() + 1);`。最后 `n` 一定是两百万吗？线程检查器会报告吗？

<details>
<summary>答案</summary>

不一定，通常远小于两百万。`load` 和 `store` 各自是原子的，但两句之间别的线程可以插进来，照样丢失更新。线程检查器不会报告，因为每次访问都是原子操作，没有数据竞争；这是逻辑上的竞态条件。应当写成 `n.fetch_add(1)`。

</details>

**第 4 题。** 线程 A 先锁 `m1` 再锁 `m2`，线程 B 先锁 `m2` 再锁 `m1`。会发生什么？说出两种修法。

<details>
<summary>答案</summary>

可能死锁：A 拿着 `m1` 等 `m2`，B 拿着 `m2` 等 `m1`，程序卡住且没有任何报错。修法一是两个线程都写 `std::scoped_lock lock(m1, m2);`。修法二是约定所有线程都按同一个顺序加锁，比如永远先 `m1` 后 `m2`。

</details>

**第 5 题。** Hector 的查询线程不拿写锁，它怎样保证不会读到一行只写了一半的数据？

<details>
<summary>答案</summary>

写者先把一行的所有列写完，再用 `release` 增加原子的已发布行数。查询开头用 `acquire` 读一次这个行数，全程只访问行号小于它的行。`release` 和 `acquire` 配对，保证读到新行数的线程能看见此前写好的全部列数据。前提是只有一个写者（由写锁保证）、列的存储位置不会搬动、已发布的行不再修改。

</details>

回到[本章目录](README.md)。下一章：[第 9 章 存储](../09-storage/README.md)
