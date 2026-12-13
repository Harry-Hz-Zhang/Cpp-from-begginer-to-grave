# 第 1 篇：线程，以及它带来的第一个问题

回到[本章目录](README.md)

先想一张空表。第一批插入 2 行，第二批插入 3 行。两批都完成时，表里应该有 5 行。如果两个线程都在更新行数，程序怎么保证这个答案？这一章就回答这个问题。这一篇先认识线程，再亲眼看一次答案算错的样子。

## 1. 谁在执行这段代码？

程序运行起来以后，操作系统会为它管理内存等资源。这样一个运行中的程序叫**进程**。进程里的代码可以分成几条各自往前执行的路线，每一条叫**线程**。最开始执行 `main` 的是主线程。你可以让它再启动一个工作线程。

在 CLion 中打开 [join.cpp](threads/join.cpp)，点击 `main` 左边的绿色三角，运行 `s08_join`。

```cpp
int sum = 0;
// 新线程通过引用访问 main 里的 sum。
std::thread worker([&sum] {
    sum = 4 + 6;
});

// 只有工作线程写完并退出后，主线程才会读这个结果。
worker.join();
std::cout << "sum=" << sum << '\n';
```

主线程创建了整数 `sum`，最初的值是 0。执行到 `std::thread worker(...)` 时，程序启动了工作线程。圆括号里是第 5 章见过的 lambda（也有人叫匿名函数），`[&sum]` 让它通过引用访问同一个 `sum`。工作线程负责把 4 加 6 的结果写进 `sum`。主线程执行 `worker.join()` 时会等工作线程结束，因此最后会打印 `sum=10`。即使工作线程先执行完了，主线程也可以正常调用 `join()` 返回。

### 源码里只写了一次，运行时却有两条路线

把 `std::thread worker([&sum] { sum = 4 + 6; });` 拆开读。最外面的 `std::thread` 是类型，`worker` 是主线程中为这个对象起的名字。构造对象时，圆括号里传入一个可调用的对象。大括号内的赋值由新线程执行。大括号外的 `worker.join()` 由主线程执行。

你可以把两条路线分别写在两列里。下面是一种可能的执行次序。

| 先后次序 | 主线程正在做什么？ | 工作线程正在做什么？ |
| --- | --- | --- |
| 第一次 | 它创建 `sum` 并写入 0。 | 工作线程还没创建。 |
| 第二次 | 它创建 `worker`，把 lambda 交给新线程。 | 工作线程已经可以执行这段函数。 |
| 第三次 | 它调用 `join()`，等待工作线程结束。 | 工作线程把 10 写入 `sum`，然后退出。 |
| 第四次 | `join()` 已经返回，主线程可以读取 10。 | 工作线程已经结束。 |

操作系统也可能先让工作线程把赋值做完，再让主线程执行 `join()`。两条路线可以轮流向前执行，也可以在不同处理器核心上同时执行。这就是为什么你能确定最后的结果，却不该只凭代码写在第几行来猜谁先拿到执行机会。

**自己观察一次。** 在赋值和最后打印的位置各设一个断点，用调试方式启动 `s08_join`。第一次停在赋值语句前，查看调试窗口里的线程列表和变量 `sum`。这时主线程还没走到打印语句。恢复执行，第二次停在打印语句前，此时 `sum` 是 10。调试器暂停会影响线程的执行时间，这个练习只用来认清每一句是谁执行的。

**可以把打印语句放在等待之前吗？** 在这个例子中不能。两个线程访问同一个普通变量，其中至少一个线程在写，又没有安排好这两次访问的先后关系，这种情况叫**数据竞争**。C++ 对这种程序的行为没有保证。你偶尔看到 10，也无法说明程序正确。下一节就让你亲眼看一次。

## 2. 两个线程不加保护地改同一个数，会怎样？

打开 [errors/race.cpp](errors/race.cpp)。它是一个故意写错的程序：两个线程各自把 `rows` 加一百万次，没有任何保护。

```cpp
int rows = 0;  // 普通整数，没有任何保护。
auto append = [&rows] {
    for (int i = 0; i < 1'000'000; ++i) {
        ++rows;  // 读旧值、加一、写回是三步，另一个线程可能插进来。
    }
};
std::thread a(append);
std::thread b(append);
```

先猜一下它会打印多少，然后运行。错误示例不参加默认构建和测试，要指名构建。下面的命令假设你已经按[本章目录](README.md)里的办法在 `/tmp/cpp-build` 配置过工程。

```bash
cmake --build /tmp/cpp-build --target s08_bad_race
/tmp/cpp-build/08-concurrency/s08_bad_race
```

下面是在本机（Apple M3，Apple clang）连续运行三次的真实输出。你的数字会不一样，每次运行也不一样。

```text
rows=1009056 expected=2000000
rows=1001317 expected=2000000
rows=1004941 expected=2000000
```

将近一半的加法不见了。原因在 `++rows` 这一句：它写起来只有一个运算符，处理器却要分三步做，先把旧值读出来，再加一，最后写回去。两个线程的三步可以交错。下面的表是其中一种交错，假设此刻 `rows` 是 0。

| 时刻 | 线程 A | 线程 B | `rows` 的值 |
| ---: | --- | --- | ---: |
| 1 | 读到旧值 0。 | | 0 |
| 2 | | 读到旧值 0。 | 0 |
| 3 | 算出 1，写回。 | | 1 |
| 4 | | 算出 1，写回。 | 1 |

两个线程各加了一次，结果却是 1。线程 B 在时刻 2 读到的旧值，到时刻 4 已经过期了，它把线程 A 的结果盖掉了。这种现象叫**丢失更新**。

这张表只是帮助理解的一种推演。真正发生数据竞争的 C++ 程序，标准不给任何保证，编译器优化以后结果还可能超出这个推演。比如打开优化时，编译器可能把一百万次加一合并成一次「加一百万」，这时你会看到 `rows=1000000`，甚至恰好看到 `2000000`。**结果恰好正确不等于程序正确。**

### 让工具替你找：线程检查器

数据竞争靠眼睛很难找，靠多跑几次也不可靠。编译器自带一个工具叫**线程检查器**（ThreadSanitizer，常简称 TSan）。它在程序运行时记录每个线程读写了哪些内存，发现两个线程没有协调就访问同一处，立刻报告。用法是在编译和链接时都加上 `-fsanitize=thread`。本章的 [CMakeLists.txt](CMakeLists.txt) 已经为同一个源文件准备了带检查器的目标。

```bash
cmake --build /tmp/cpp-build --target s08_bad_race_tsan
/tmp/cpp-build/08-concurrency/s08_bad_race_tsan
```

下面是本机真实报告里最关键的几行（地址和进程号每次不同，这里省略了）。

```text
WARNING: ThreadSanitizer: data race (pid=…)
  Write of size 4 at 0x… by thread T2:
    #0 main::$_0::operator()() const race.cpp:9 (s08_bad_race_tsan:arm64+0x…)
  Previous write of size 4 at 0x… by thread T1:
    #0 main::$_0::operator()() const race.cpp:9 (s08_bad_race_tsan:arm64+0x…)
  Location is stack of main thread.
SUMMARY: ThreadSanitizer: data race race.cpp:9 in main::$_0::operator()() const
ThreadSanitizer: reported 1 warnings
```

读报告的顺序是这样的。

1. 第一行 `data race` 说明问题的种类是数据竞争。
2. `Write of size 4 ... by thread T2` 说线程 T2 写了 4 个字节，也就是一个 `int`。下面缩进的一行是它当时执行到哪里：`race.cpp:9`，正是 `++rows` 那一行。`main::$_0::operator()` 是编译器给 lambda 起的内部名字。
3. `Previous write ... by thread T1` 说在这之前线程 T1 也写了同一处，位置同样是第 9 行。
4. `Location is stack of main thread` 说这 4 个字节在主线程的栈上，也就是 `main` 里的局部变量 `rows`。

三条信息合起来就是：两个线程在第 9 行同时写 `main` 的局部变量。修法在[下一篇](2-locks.md)和[第 3 篇](3-atomic.md)。

带检查器的程序会慢好几倍，所以它只用在开发和测试的时候。怎样给整个工程打开检查器，见第 7 章的[构建类型和检查器](../07-build/cmake/configs.md)，对应的示例目录是 [07-build/12-build-types](../07-build/12-build-types)。

> 📝 **工程经验**：并发的错误有一个讨厌的特点，它出现的概率可能只有万分之一，在你的机器上跑一百遍都是对的，上线以后才出事。所以真实工程不靠「多跑几次」来保证，而是把线程检查器做成一种固定的构建方式，让全部测试在检查器下定期运行。Hector 的 `cmake/HectorSanitizers.cmake` 提供了两个开关 `HECTOR_ENABLE_ASAN_UBSAN` 和 `HECTOR_ENABLE_TSAN`，`CMakePresets.json` 里有一组名字叫 `tsan` 的预设。它的并发测试（在 `tests/core/engine_test.cpp` 里搜索 `Concurrent`，例如 `ConcurrentWritersAreSerialized`）就是为了在这种构建下运行而写的。地址检查器和线程检查器不能同时打开，这个文件开头就检查了这一点：两个开关同时为真时直接报错 `mutually exclusive`。所以要分成两种构建。

## 3. 忘了 `join` 会怎样？

`std::thread` 对象和它管理的线程是两样东西。对象是 `main` 里的一个局部变量，线程是操作系统里一条正在执行的路线。如果对象要销毁了，线程却还没有人等，标准库认为这是程序员的疏忽，会直接终止整个程序。[errors/forget.cpp](errors/forget.cpp) 演示了这一点。

```cpp
int main() {
    std::thread worker([] { std::cout << "working\n"; });
    // 这里既没有 join 也没有 detach。main 结束时 worker 要析构，标准库会直接终止整个程序。
}
```

```bash
cmake --build /tmp/cpp-build --target s08_bad_forget
/tmp/cpp-build/08-concurrency/s08_bad_forget; echo "exit=$?"
```

本机的真实输出如下。`working` 这一行有时出现、有时不出现，取决于工作线程来不来得及打印。退出码 134 表示程序是被 `abort` 终止的。

```text
working
libc++abi: terminating
exit=134
```

为什么标准库这么严厉，而不是替你悄悄等一下？因为两种「悄悄处理」都有风险：悄悄等，程序可能永远卡在一个你没想到的地方；悄悄放手不管，线程可能继续使用已经销毁的变量。所以它要求你明确表态。表态的办法有三种。

| 办法 | 含义 | 什么时候用 |
| --- | --- | --- |
| `worker.join()` | 等线程结束。 | 绝大多数情况。 |
| `std::jthread` | 析构时自动 `join`。 | C++20 起可用，省去手写 `join`。 |
| `worker.detach()` | 放手，线程自己跑完，再也无法等它。 | 很少用。放手以后你无法知道它何时结束，它用到的所有变量都必须活得比它久。 |

运行 [s08_jthread](threads/jthread.cpp)，输出 `sum=10`。

```cpp
int sum = 0;
{
    // std::jthread 的析构函数会先 join 再销毁，所以这里不用手写 worker.join()。
    std::jthread worker([&sum] { sum = 4 + 6; });
}  // worker 在这个右花括号处析构。它等工作线程写完 sum 才放行。
std::cout << "sum=" << sum << '\n';
```

这是第 3 章「构造时取得，析构时归还」的又一次应用：把「等线程结束」交给析构函数，就不会因为中途 `return` 或者抛异常而漏掉。

**改一处，先猜再运行：** 去掉 `jthread.cpp` 里包着 `worker` 的那一对花括号。`worker` 要到 `main` 结束才析构，打印语句和工作线程的赋值就没有了先后关系，这又是一个数据竞争。你多半仍然看到 `sum=10`，但线程检查器会报告它。

> 📝 **工程经验**：真实服务里线程通常活得很久，「谁负责等它结束」必须写在明处。Hector 的 `src/server/main.cpp` 末尾专门起了一个线程等待退出信号，收到以后关闭服务器，`main` 的最后再对这个线程调用 `join`。Infinity 的 `TaskScheduler::UnInit`（`src/scheduler/task_scheduler_impl.cpp`）先给每个工作线程的队列里放一个表示结束的任务，再逐个 `join`。两处的共同点是：先通知线程该结束了，再等它。只 `join` 不通知，会永远等下去。`detach` 在 Infinity 里也能找到一处，`src/network/pg_server_impl.cpp` 为每个新连接起一个线程后调用了 `connection_thread.detach()`，代价是它必须另外用计数器记住还有多少连接没有结束。

## 4. 线程里用到的变量，能活到线程用完吗？

lambda 的方括号决定它怎样拿到外面的变量：`[&x]` 是按引用，线程用的就是外面那个变量本身；`[x]` 是按值，线程带走一份副本。线程可能比创建它的函数活得久，所以这个选择关系到变量的寿命。打开 [capture.cpp](threads/capture.cpp)，运行 `s08_capture`，输出 `total=7`。

```cpp
// 这个函数启动线程以后立刻返回，线程由调用者去 join。
std::thread start(int& total) {
    int count = 3;  // 局部变量。函数一返回它就销毁了，线程却可能还没开始运行。

    // count 按值捕获：线程带走的是自己的一份副本，不怕 start 先返回。
    // total 按引用捕获：它是 main 里的变量，main 会一直等到线程结束，所以引用始终有效。
    return std::thread([count, &total] { total += count; });
}
```

| 变量 | 定义在哪里 | 什么时候销毁 | 应该怎样捕获 |
| --- | --- | --- | --- |
| `count` | `start` 里的局部变量。 | `start` 返回时，可能早于线程开始运行。 | 按值。 |
| `total` | `main` 里的局部变量。 | `main` 结束时，那时线程已经被 `join`。 | 可以按引用。 |

如果图省事写成 `[&]`，把两个变量都按引用捕获，就是 [errors/dangling_capture.cpp](errors/dangling_capture.cpp)。线程睡醒时 `start` 早已返回，`count` 所在的内存已经归还。在本机不加检查器运行六次，六次都打印 `total=5`（正确答案是 7），没有任何报错。用地址检查器构建以后，问题才现形。

```bash
cmake --build /tmp/cpp-build --target s08_bad_dangling_capture
/tmp/cpp-build/08-concurrency/s08_bad_dangling_capture
```

```text
ERROR: AddressSanitizer: stack-use-after-return on address 0x… at pc 0x… bp 0x… sp 0x…
READ of size 4 at 0x… thread T1
    #0 … start(int&)::$_0::operator()() const dangling_capture.cpp:11
    …
    [32, 36) 'count' (line 7) <== Memory access at offset 32 is inside this variable
```

报告说线程 T1 在第 11 行读了 4 个字节，这 4 个字节是第 7 行定义的 `count`，而它所在的函数已经返回（`stack-use-after-return`）。这类错误地址检查器默认不查，本章的 `CMakeLists.txt` 给这个目标加了 `-fsanitize-address-use-after-return=always` 才查得出来。

判断的方法只有一句话：**按引用捕获之前，先问这个变量会不会比线程先销毁。** 拿不准就按值捕获，或者用第 3 章的 `std::shared_ptr` 让线程也成为持有者。

## 5. 每个线程能不能只管自己的数据？

避免数据竞争最省事的办法是根本不共享。运行 [s08_local](threads/local.cpp)，结果是 `visits=2 1`。

```cpp
int visit() {
    // 每个线程第一次经过这里时，都会得到自己的一份计数。
    thread_local int visits = 0;
    return ++visits;
}
```

函数中的 `thread_local` 让每个线程都有自己的访问次数。线程 A 调用两次，线程 B 调用一次。两者的先后顺序不会改变各自的次数。主线程等双方结束后才打印。

**改一处，先猜再运行：** 把 `thread_local` 改成 `static`。两个线程共用同一个计数，这又成了数据竞争。本机运行六次都是 `visits=2 3`：线程 A 先数到 2，线程 B 接着数到 3。如果线程 B 抢先，也可能是 `visits=3 1`。

在 [Hector 的图搜索实现](https://github.com/Harry-Hz-Zhang/Hector/blob/1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287/src/index/hnsw/hnsw_impl.cpp#L293) 第 293 行，`thread_local VisitedList visited` 让每个搜索线程拥有自己的访问记录。这样，线程 A 记录「我看过这个点」时，不会改掉线程 B 的这份记录。这个链接指向一个固定的提交，你本机的 Hector 如果更新过，行号可能对不上，请按 [Hector 源码导读](../source-guide/Hector.md)开头的办法核对，或者直接搜索 `thread_local`。本章后面的 Hector 和 Infinity 链接都是这样。

> 📝 **工程经验**：这里用 `thread_local` 还有一层性能上的考虑。访问记录是一个和点数一样长的数组，每次查询都重新申请一遍很浪费。声明成 `thread_local` 以后，每个线程只在第一次查询时申请，以后的查询重复使用同一块内存。这是「每个线程一份缓存」的常见用法：既不用加锁，又省掉了反复申请。代价是线程数乘以数组大小的内存会一直占着，所以它只适合线程数量固定的场合。

下一篇：[锁](2-locks.md)
