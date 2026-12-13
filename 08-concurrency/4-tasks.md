# 第 4 篇：任务队列、线程池和取回结果

上一篇：[原子变量](3-atomic.md)

前三篇的线程都是「创建出来，做一件事，结束」。真实服务里创建线程有开销，更常见的做法是让几个线程一直活着，有任务就做，没任务就等。这一篇先解决「怎样等」，再把它拼成一个线程池，最后讲怎样把结果拿回来。

## 1. 工作线程暂时没有任务，怎么办？

运行 [s08_queue](tasks/queue.cpp)，结果是 `task=6`。主线程负责把任务放入队列，叫**生产者**。工作线程负责取走任务，叫**消费者**。这里的 6 是任务编号。

```cpp
std::thread consumer([&] {
    std::unique_lock lock(mutex);
    // 暂时没有任务时，等待操作会释放锁，让生产者有机会入队。
    available.wait(lock, [&] { return !tasks.empty(); });
    int task = tasks.front();
    tasks.pop();
    lock.unlock();
    std::cout << "task=" << task << '\n';
});
```

最笨的等法是写一个循环不停地问「有任务吗」，它会白白占满一个处理器核心。`std::condition_variable` 叫**条件变量**，它能让线程睡着，直到别人通知它再醒来检查。例子里的条件写成 `!tasks.empty()`，意思是队列里至少有一项工作。

| 谁先执行？ | 程序怎样继续？ |
| --- | --- |
| 消费者先拿到锁。 | 它看到队列是空的，等待时会释放锁。生产者随后拿到锁，放入 6，解锁并发出通知。消费者重新拿到锁、检查条件，取走 6。 |
| 生产者先放好任务。 | 消费者第一次检查时就发现队列有内容，它直接取走 6。 |

为什么这里换成了 `std::unique_lock`？等待过程中需要暂时放开锁，醒来后又得重新拿锁。`std::lock_guard` 只会在构造时加锁、析构时解锁，中途不能放开，`std::unique_lock` 可以。程序取出任务后还会主动解锁，再打印结果，这样其他线程无需等它打印完才能使用队列。

队列里的 6 由 `tasks.front()` 读出，`tasks.pop()` 才真正删除它。这里先把编号复制到局部整数 `task`，所以删除队首、放开锁后，打印语句仍然有自己的值可用。

### `wait` 为什么一定要带上条件

`wait` 有两种写法：`wait(lock)` 只等通知，`wait(lock, 条件)` 等到条件成立。[wakeup.cpp](tasks/wakeup.cpp) 把两种写法放在同一个场景里：生产者**先**放好任务并发出通知，消费者**后**来。

```cpp
// 生产者先把任务放好并发出通知。这时还没有任何人在等，这次通知就「落空」了。
{
    std::lock_guard lock(mutex);
    tasks.push(6);
}
available.notify_one();

std::unique_lock lock(mutex);
// 写法一：不带条件，只等通知。通知已经过去了，所以它等不到，半秒后超时。
const auto status = available.wait_for(lock, std::chrono::milliseconds(500));

// 写法二：带条件。wait 先检查条件，队列里已经有任务，所以根本不用睡，立刻返回。
available.wait(lock, [&] { return !tasks.empty(); });
```

运行 `s08_wakeup`，输出如下。

```text
no predicate: timeout
with predicate: task=6
```

通知不会被存起来。发出通知的那一刻没有人在等，它就消失了。这叫**丢失通知**。写法一为了让你看到结果，用了最多等半秒的 `wait_for`；如果换成不限时的 `wait(lock)`，程序就永远停在那里，而任务明明就在队列里。

带条件的写法等价于下面这个循环。

```cpp
while (tasks.empty()) {
    available.wait(lock);
}
```

它先检查条件再决定睡不睡，所以不怕通知来得太早。醒来以后还要再检查一遍，原因有两个。

- **虚假唤醒**：操作系统允许等待在没有任何通知的时候自己结束。标准明确说了这一点，程序必须自己复查。
- **被别人抢先**：有多个消费者时，你被叫醒了，但等你重新拿到锁，任务可能已经被另一个消费者取走。

所以规则只有一条：**条件变量永远和一个条件一起用，条件放在锁里检查。** 条件变量只负责「叫醒」，「该不该继续」由条件说了算。

消费者拿着锁检查队列。如果队列为空，`wait` 把「释放锁」和「进入等待」连在一起完成，中间没有空隙。这样就不会出现「刚检查完是空的，还没睡着，生产者的通知就过去了」的情况。

## 2. 队列空了，应该等下一项还是结束线程？

运行 [s08_drain](tasks/drain.cpp)。这一次生产者放入 6 和 9，随即把 `closed` 设成真，表示以后不再添加任务。工作线程仍然要把这两项做完。

```cpp
while (true) {
    std::unique_lock lock(mutex);
    // 有工作时可以取任务，确定不会再来任务时也得醒来。
    changed.wait(lock, [&] { return closed || !tasks.empty(); });
    if (tasks.empty()) {
        break;  // 通过上面的判断后队列仍为空，说明已经收工。
    }
    ...
}
```

| 工作线程重新检查条件时 | 队列里有什么？ | 这一轮做什么？ |
| --- | --- | --- |
| 生产者还没有放入任务，`closed` 为假。 | 队列为空。 | 工作线程放开锁并等待。 |
| 生产者已经放好任务，`closed` 为真。 | 队列里有 6 和 9。 | 工作线程取走 6，打印 `task=6`。 |
| 工作线程再次进入循环。 | 队列里只剩 9。 | 工作线程取走 9，打印 `task=9`。 |
| 工作线程第三次检查已关闭的队列。 | 队列为空。 | 工作线程退出循环，主线程等它结束后打印 `stopped`。 |

注意 `closed || !tasks.empty()` 里的 `||` 表示「或」。只要有事可做，或者已经确定不再有新任务，就不用继续等。等候结束后若队列仍空，就能推断这次醒来是因为已经关闭。先把排队的任务做完再退出，这种停法叫**优雅停机**。

**改一处，先猜再运行：** 只注释掉两行 `tasks.push`，保留关闭和通知。即使没有任务，程序也能打印 `stopped` 后结束。

对照 [Infinity 的 BlockingQueue](https://github.com/infiniflow/infinity/blob/d24c9383364690d5aae4534c452b3a8983c853a3/src/common/blocking_queue.cppm#L43-L54)，再找 `Dequeue`。当队列有容量限制时，生产者也可能需要等。你能指出哪一处在等空位、哪一处在等任务吗？（`Enqueue` 里的 `full_cv_.wait(lock, ...)` 在等空位。两处的 `wait` 都带了条件。）

## 3. 把队列和线程装进一个类：最小的线程池

把上一节的队列、锁、条件变量、关闭标记和几个工作线程装进一个类，就是**线程池**。[pool.cpp](tasks/pool.cpp) 里的 `Pool` 大约五十行，分成四部分。

| 部分 | 代码 | 对应前面哪个示例 |
| --- | --- | --- |
| 启动 | 构造函数里创建若干个线程，每个都执行 `run()`。 | `s08_join` |
| 提交 | `submit` 在锁里把任务放进队列，再 `notify_one`。 | `s08_queue` 的生产者 |
| 工作循环 | `run` 里等「已关闭或有任务」，取出任务，在锁外执行。 | `s08_drain` 的消费者 |
| 停机 | 析构函数设置 `closed_`，`notify_all`，逐个 `join`。 | `s08_drain` 的关闭，加上 `s08_jthread` 的思路 |

工作循环是核心。

```cpp
void run() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(mutex_);
            changed_.wait(lock, [this] { return closed_ || !tasks_.empty(); });
            if (tasks_.empty()) {
                return;  // 已经关闭，而且队列空了，这个工作线程可以下班。
            }
            task = std::move(tasks_.front());
            tasks_.pop();
        }
        task();  // 在锁外执行任务，别的线程才能同时取下一个任务。
    }
}
```

`std::function<void()>` 是第 5 章见过的类型，能装下任何「不要参数、没有返回值」的可调用对象。任务是在内层花括号**之外**执行的，那时锁已经放开。如果在锁里执行任务，两个工作线程就只能一个一个地干，线程池就白建了。

`main` 提交四个任务，分别把 1、4、9、16 加到一个原子整数上。运行 `s08_pool`，输出 `sum=30`。`pool` 所在的花括号结束时析构函数运行，它保证四个任务全部做完、两个线程全部退出，之后主线程才读 `sum`。

这个类里有三个细节，每一个写错都会出事。

1. **析构函数用 `notify_all`，不是 `notify_one`。** 有两个工作线程在等，只叫醒一个的话，另一个永远睡着，`join` 也就永远不返回。本机实验：把它改成 `notify_one`，再在 `main` 的 `pool` 析构之前加一句 `std::this_thread::sleep_for(std::chrono::milliseconds(100));` 让两个线程都进入等待，程序五次运行五次都卡住。不加这句睡眠时往往不卡，因为工作线程还在忙，会自己看到 `closed_`。这正是并发错误难找的原因。
2. **成员 `threads_` 声明在最后。** 成员按声明顺序构造。线程一启动就会用到 `mutex_`、`tasks_` 这些成员，它们必须先构造好。
3. **任务按值捕获自己的数据。** `pool.submit([&sum, value] { ... })` 里的 `value` 是循环变量，每一轮都不同，必须按值带走。`sum` 活得比线程池久，可以按引用。这就是第 1 篇讲的捕获寿命。

> 📝 **工程经验**：真实工程的线程池和这个骨架一样，区别在队列怎么分。Infinity 的 `BottomExecutor::Start`（`src/storage/wal/bottom_executor_impl.cpp`）给每个线程配了一条自己的阻塞队列，线程的 lambda **按值**捕获队列的共享指针，循环里取到空指针就退出；`Stop` 给每条队列放一个空指针再 `join`。用一个特殊的任务当「下班信号」，和我们用 `closed_` 标记是同一件事的两种写法。它用多条队列而不是一条，是因为所有线程抢同一把队列锁，线程多了以后这把锁本身会成为瓶颈。

## 4. 怎样取回结果，再把几份结果合起来？

上面的线程池任务没有返回值，结果是靠写一个共享的原子变量带出来的。标准库有专门传递结果的工具。

### 一对连着的端点：`promise` 和 `future`

运行 [s08_promise](tasks/promise.cpp)，输出 `squared=25`。

```cpp
// promise 是「写结果的一端」，future 是「取结果的一端」，两者连着同一个存放结果的位置。
std::promise<int> answer;
std::future<int> result = answer.get_future();

// promise 不能复制，只能用 std::move 把它交给工作线程。
std::thread worker([promise = std::move(answer)]() mutable {
    promise.set_value(3 * 3 + 4 * 4);  // 写入结果，并唤醒正在 get 的线程。
});

// 结果还没写好时，get 会等。它只能调用一次。
std::cout << "squared=" << result.get() << '\n';
```

它其实就是第 3 篇 `publish.cpp` 的包装：一个放结果的位置，加上「写好了没有」的标记和等待。区别是它把这些细节藏了起来，还能传递异常：工作线程调用 `promise.set_exception(...)`，主线程的 `get()` 就会把这个异常重新抛出来。

lambda 后面的 `mutable` 是必须的。lambda 默认不允许修改自己按值捕获的东西，而 `set_value` 要修改 `promise`。

### 更省事的 `std::async`

如果只是想「另起一个线程算个东西，回头拿结果」，`std::async` 把创建线程、`promise`、`join` 全包了。

| 文件和目标 | 输出 | 你可以先关注什么？ |
| --- | --- | --- |
| [tasks/future.cpp](tasks/future.cpp) 的 `s08_future` | `squared=25` | `std::async` 用指定的异步方式启动计算。`std::future<int>` 表示将来可以取回一个整数。`get()` 在需要时等待并取回结果。两个坐标分别相差 3 和 4，平方后相加得到 25。 |
| [tasks/schedule.cpp](tasks/schedule.cpp) 的 `s08_schedule` | `squares: 1 4 9 16` | 两个工作线程从同一个计数器领取不同的下标。每个人只写自己领到的位置。即使一个线程领完所有任务，答案也不会变。 |
| [tasks/merge.cpp](tasks/merge.cpp) 的 `s08_merge` | `nearest=2` | 程序把一批候选分成两组，每组叫一个分片。两组分别找出最小距离平方 4 和 2。最后在这两个数中取较小的 2。 |

`std::async` 的第一个参数请始终写 `std::launch::async`。不写的话，标准允许它不起新线程，而是拖到你调用 `get()` 的时候才在当前线程里算，那就没有并行了。

### 两个线程写同一个数组也没问题的原因

在 `s08_schedule` 中，数组在启动线程前就有四个位置，运行期间不会增减位置。`next.fetch_add(1, ...)` 每次返回加一前的旧编号。假设线程 A 先领到 0，线程 B 再领到 1，此时 `next` 已经变成 2。即使 B 先算完，它写的也是 `squares[1]`，不会改动 A 正在写的 `squares[0]`。两个线程写的是不同的元素，没有任何一个位置被两个线程同时访问，所以这不是数据竞争。

继续想一下最后两次领取。4 已经超出下标范围，拿到 4 的线程执行 `break`，另一个线程还会再领到 5，随即退出。两次 `join()` 之后，`next` 已经是 6，成功完成的任务却只有 4 项。你可以在打印前打断点核对。`next` 记录的是下一次会发出的编号，拿它当成完成数就会多算。

`s08_merge` 则是事先分好两组，再发出两次计算。两次 `std::async` 都用 `std::launch::async` 指定异步执行。主线程在调用第一个 `get()` 之前已经交出了两份工作。哪怕右边先算完，结果也会保留到主线程来取。若把第一个 `get()` 移到创建右边任务之前，右边就得等左边完成才能开始。

调度就是安排谁来做哪一份工作。你可以在 [Hector 的并行建图代码](https://github.com/Harry-Hz-Zhang/Hector/blob/1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287/src/index/hnsw/hnsw_impl.cpp#L208-L224) 找到和 `s08_schedule` 几乎一样的 `next.fetch_add(1, std::memory_order_relaxed)` 和 `join`。再读 [Infinity 源码导读](../source-guide/Infinity.md)里讲 `TaskScheduler` 的那一节「把任务交给工作线程」，对照它怎样把查询拆成任务。

**最后给自己留一个问题。** 如果要求最近的两条，能不能每组仍然只交回一条？请在纸上算一遍。假设左组是 `1、2、9`，右组是 `5、6、7`。每组只交回一条时，主线程只看见 1 和 5，就错过了左组的 2。若要得到准确的前两条，每组可以先交回本组最好的两条，主线程再从所有候选中选两条。

## 5. CMake 怎样知道这些例子要用线程？

打开本章的 [CMakeLists.txt](CMakeLists.txt)。`find_package(Threads REQUIRED)` 让 CMake 查找当前平台的线程支持。找到后，`Threads::Threads` 就代表使用它需要的编译和链接设置。每个例子用 `target_link_libraries` 声明自己需要这些设置。`PRIVATE` 表示这份依赖只供当前目标使用。不同平台可能需要不同的选项，所以这里把选择交给 CMake。想知道它到哪里去找，可以对照[如何查找线程包](../07-build/cmake/packages.md)。

文件末尾还有两处值得看。一处是给本章每个测试设置了 10 秒的时限：并发程序写错了常常是卡住而不是崩溃，没有时限的话一次测试会永远挂着。另一处是 `errors/` 目录下的几个目标都带着 `EXCLUDE_FROM_ALL`，表示默认构建时跳过它们，只有指名才构建，所以故意写错的程序不会影响正常的构建和测试。

下一篇：[真实服务里的线程、小结、练习和自测](5-service.md)
