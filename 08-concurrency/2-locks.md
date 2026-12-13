# 第 2 篇：锁

上一篇：[线程，以及它带来的第一个问题](1-threads.md)

上一篇的 `s08_bad_race` 丢了将近一半的加法，因为两个线程的「读旧值、加一、写回」交错在了一起。最直接的修法是让这三步不被打断：一个线程做完，另一个才能开始。

## 1. 两个线程都要改行数时，让它们轮流

运行 [s08_mutex](locks/mutex.cpp)。你会得到 `rows=5`。

```cpp
int rows = 0;
std::mutex mutex;
auto append = [&](int count) {
    // 两个线程都要读旧值、加上自己的数量、再写回。让它们轮流做完这组操作。
    std::lock_guard lock(mutex);
    rows += count;
}; // 离开函数时，lock 的析构函数会解锁。

std::thread a(append, 2);
std::thread b(append, 3);
```

`std::mutex` 是一把**互斥锁**，某一时刻最多只有一个线程能持有它。两个线程都在修改之前用 `std::lock_guard` 拿同一把锁。先拿到锁的线程完成整个加法，离开作用域时自动解锁。另一个线程随后就能读到更新后的数。把上一篇的交错表重画一遍，加了锁以后是这样的。

| 时刻 | 线程 A（加 2） | 线程 B（加 3） | `rows` 的值 |
| ---: | --- | --- | ---: |
| 1 | 拿到锁。 | | 0 |
| 2 | 读到旧值 0。 | 想拿锁，拿不到，停下来等。 | 0 |
| 3 | 算出 2，写回。 | 仍在等。 | 2 |
| 4 | 离开作用域，解锁。 | 拿到锁。 | 2 |
| 5 | | 读到旧值 2，算出 5，写回，解锁。 | 5 |

线程 B 在时刻 2 想读旧值，却被锁挡住了，所以它读到的一定是线程 A 写完以后的值。

### 同一把锁究竟在哪里

`std::mutex mutex;` 写在 lambda 外面，因此 `main` 只创建了一把锁。再看定义 `append` 的那一行，`[&]` 让函数通过引用使用外面的 `rows` 和 `mutex`。后面括号里的 `int count` 则是每次调用都有一份的参数。

`std::thread a(append, 2)` 把函数和数字 2 交给新线程，让它执行相当于 `append(2)` 的工作。另一个线程执行的是 `append(3)`。两次调用各自创建一个局部对象 `lock`，但这两个对象要争取的是外面的同一把 `mutex`。从拿到锁到释放锁之间受保护的代码叫**临界区**。若把 `mutex` 的声明也挪进函数，每次调用都能拿到自己的锁，双方就无法协调对 `rows` 的修改了。

| 哪个线程先拿到锁？ | 第一次修改结束时有几行？ | 第二次修改结束时有几行？ |
| --- | ---: | ---: |
| 插入 2 行的线程先拿到锁。 | 2 | 5 |
| 插入 3 行的线程先拿到锁。 | 3 | 5 |

**改一处，先猜再运行：** 把 `std::thread b(append, 3)` 中的 3 改成 7，再运行一次。两次加法的次序仍由系统安排，最终的行数应该是 9。本章每个「改一处」练完以后，都请把文件改回原样，课程测试会按原来的输出核对。

为什么用 `std::lock_guard` 而不是自己调用 `mutex.lock()` 和 `mutex.unlock()`？理由和第 3 章的智能指针一样：临界区里只要有一处提前 `return` 或者抛出异常，手写的 `unlock()` 就被跳过了，这把锁再也没人能拿到。把解锁交给析构函数就不会漏。

> 📝 **工程经验**：锁保护的是**数据**，不是代码。读代码时看到一把锁，第一件事是找出它保护哪些变量，然后检查这些变量的每一处读写是不是都在这把锁里。好的工程会把这件事写在锁的声明旁边。Hector 的 `src/core/core.cppm` 里，`Engine` 的两把锁 `write_mu_` 和 `catalog_mu_` 上方各有一段注释，说明它们分别保护什么、允许谁和谁并发。写自己的类时也照这样做：每声明一把锁，就在旁边写一行「保护哪几个成员」。

## 2. 两把锁：小心互相等

一把锁不会出事，两把就可能。假设有两张表，各有一把锁，现在要把一行从一张表搬到另一张。[errors/deadlock.cpp](errors/deadlock.cpp) 的写法是先锁来源、再锁目标。

```cpp
void move_row(Table& from, Table& to) {
    std::lock_guard first(from.mutex);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));  // 故意停一下，让对方有时间拿到另一把锁。
    std::lock_guard second(to.mutex);
    --from.rows;
    ++to.rows;
}
```

单独看没有问题。可是 `main` 里有两个线程，一个执行 `move_row(a, b)`，另一个执行 `move_row(b, a)`。

| 时刻 | 线程 one：`move_row(a, b)` | 线程 two：`move_row(b, a)` |
| ---: | --- | --- |
| 1 | 拿到 `a` 的锁。 | 拿到 `b` 的锁。 |
| 2 | 想拿 `b` 的锁，它在线程 two 手里，等。 | 想拿 `a` 的锁，它在线程 one 手里，等。 |
| 3 | 永远在等。 | 永远在等。 |

两个线程各拿着对方需要的锁，谁也不肯先放。这种局面叫**死锁**。构建并运行它。

```bash
cmake --build /tmp/cpp-build --target s08_bad_deadlock
/tmp/cpp-build/08-concurrency/s08_bad_deadlock
```

程序什么也不打印，也不退出，按 Ctrl+C 才能结束。死锁的症状就是「卡住」，没有报错信息。这时要看每个线程停在哪里。在 CLion 里用调试方式启动，等它卡住以后点暂停，在线程列表里逐个查看调用栈。本机实测，两个线程都停在 `deadlock.cpp` 第 16 行，也就是 `std::lock_guard second(to.mutex);`，再往里是 `std::mutex::lock()`。两个线程停在同一行拿锁，手里又各有一把锁，这就是死锁的典型样子。

这里要如实说明一点：有些资料说线程检查器能报告「加锁顺序相反」，但在本机的 Apple clang 上，用 `-fsanitize=thread` 构建这个程序没有得到任何报告，程序照样卡住。所以排查死锁主要还是靠调试器看线程的调用栈。

### 修法：一次拿齐，或者永远按同一个顺序拿

运行 [s08_transfer](locks/transfer.cpp)，输出 `a=10 b=10`。两个线程方向相反，各搬十万次，没有卡住，总行数也没变。

```cpp
void move_row(Table& from, Table& to) {
    // std::scoped_lock 一次接收两把锁。它内部保证不会出现「各拿一把、互相等待」的局面。
    std::scoped_lock lock(from.mutex, to.mutex);
    --from.rows;
    ++to.rows;
}  // 离开函数时两把锁一起放开。
```

`std::scoped_lock` 可以同时接收多把锁。它的做法大致是：拿到第一把以后试着拿第二把，拿不到就把第一把也放开，换个顺序重来，所以不会出现「拿着一把死等另一把」。

另一种修法是全工程约定一个固定的加锁顺序，比如「永远先锁地址小的那张表」。只要所有线程都按同一个顺序拿，就不可能互相等。

**改一处，先猜再运行：** 把 `transfer.cpp` 里的 `std::scoped_lock lock(from.mutex, to.mutex);` 换成两行 `std::lock_guard first(from.mutex); std::lock_guard second(to.mutex);`。程序多半会卡住，按 Ctrl+C 结束。

> 📝 **工程经验**：避免死锁最可靠的办法是**尽量不要同时拿两把锁**。Hector 并行建图时有 1024 把分段锁（`src/index/hnsw/hnsw_impl.cpp` 的 `BuildLocks`），它上方的注释写的是「按行号分组，同一时刻只锁住一组，锁外做搜索」。每个线程任何时刻手里最多一把锁，死锁的条件就不成立。实在要拿多把时才用 `std::scoped_lock`，Infinity 里也大量使用它（例如 `src/storage/secondary_index/common_query_filter.cppm`），不过多数地方只传一把锁，是把它当作 `std::lock_guard` 的替代品。

## 3. 两个查询只读数据，也要轮流等吗？

互斥锁不区分读和写，两个只读的查询也得排队。读不会改变数据，多个读者同时进行并没有危险。**读写锁** `std::shared_mutex` 区分了这两种情况。

| 现在谁持有锁 | 再来一个读者 | 再来一个写入者 |
| --- | --- | --- |
| 没有人。 | 可以进。 | 可以进。 |
| 一个或多个读者（`std::shared_lock`）。 | 可以进。 | 等。 |
| 一个写入者（`std::unique_lock`）。 | 等。 | 等。 |

先看 [readers.cpp](locks/readers.cpp)，它演示两种锁的写法。写入者通过 `std::unique_lock` 独占这把锁，更新行数后离开大括号。此时两次查询才开始，各自用 `std::shared_lock` 获取共享读锁。它们可以同时读取行数，各自读到了 6。运行 `s08_readers`，输出的 `total=12` 是两次读取结果相加，表里仍然只有 6 行。

`readers.cpp` 里写入在前、读取在后，读和写并没有真的同时发生。[rw.cpp](locks/rw.cpp) 让一个写线程和两个读线程同时运行。

```cpp
int rows = 0;       // 表里有几行。
int checksum = 0;   // 约定它永远等于 rows 的两倍。写入者要分两句才能改完。

std::thread writer([&] {
    for (int i = 0; i < 20'000; ++i) {
        std::unique_lock lock(mutex);  // 独占：改这两个数的中途，不允许任何读者进来。
        ++rows;
        checksum += 2;
    }
});
auto read = [&](int& bad) {
    for (int i = 0; i < 20'000; ++i) {
        std::shared_lock lock(mutex);  // 共享：两个读者可以同时持有，但会把写入者挡在外面。
        if (checksum != rows * 2) {
            ++bad;
        }
    }
};
```

写入者要改两个数才算改完。在 `++rows` 和 `checksum += 2` 之间，数据处于「改了一半」的状态，约定暂时不成立。读写锁保证读者永远看不到这个中间状态。运行 `s08_rw`，输出 `rows=20000 broken=0`。

**改一处，先猜再运行：** 把读者的 `std::shared_lock lock(mutex);` 注释掉。读者可能正好在两句之间读到数据。本机运行三次，`broken` 分别是 142、259、150。这已经是数据竞争，线程检查器会立刻报告。

读写锁并不总是比互斥锁快。它内部要记录有几个读者，本身比互斥锁重。只有读远多于写，而且每次读要持有锁一段时间的时候，它才划算。

## 4. 换上新版本时，还在用旧版本的读者怎么办？

读写锁要求写入者等所有读者离开。如果一次查询要跑几十毫秒，写入者就要等几十毫秒。有没有办法让查询只在锁里待一瞬间？

[snapshot.cpp](locks/snapshot.cpp) 先用单线程把思路讲清楚。这里用整数 4 和 6 代表两个版本，用两个依次执行的作用域演示。查询在读锁里复制了指向旧对象的共享指针。替换发生后，旧对象仍有使用者。运行 `s08_snapshot`，你会看到 `old=4 new=6`。

用纸画两个小框，分别写上 `current` 和 `reading`。最初只有 `current` 指向存着 4 的对象。执行 `reading = current` 后，两个指针都指向同一个 4，这个对象有两份持有它的共享指针。随后 `current` 改为指向新建的 6，旧对象还剩 `reading` 这一份持有者。你可以在最后的输出语句前临时打印 `reading.use_count()` 和 `current.use_count()`，这个单线程练习里两者都是 1。

[swap.cpp](locks/swap.cpp) 把同样的做法放进真正并发的程序：写线程连续换 1000 个版本，读线程同时读 1000 次。

```cpp
std::thread writer([&] {
    for (int v = 1; v <= 1000; ++v) {
        auto next = std::make_shared<const Index>(Index{v, v * 2});  // 新版本在锁外慢慢建好。
        std::unique_lock lock(mutex);
        current = std::move(next);  // 锁里只做一次指针替换。
    }
});
std::thread reader([&] {
    for (int i = 0; i < 1000; ++i) {
        std::shared_ptr<const Index> mine;
        {
            std::shared_lock lock(mutex);
            mine = current;  // 锁里只复制指针。复制之后这个版本至少还有我这一个持有者。
        }
        if (mine->doubled != mine->version * 2) {  // 锁外使用。
            ++broken;
        }
    }
});
```

运行 `s08_swap`，输出 `version=1000 broken=0`。这里有三件事分工明确。

| 谁 | 负责什么 |
| --- | --- |
| 读写锁 | 只保护 `current` 这个指针本身的读和写，持有时间极短。 |
| `std::shared_ptr` | 让旧版本活到最后一个读者用完，然后自动销毁。 |
| `const Index` | 版本建好以后不再修改，所以多个读者在锁外同时读它是安全的。 |

第三条最容易被忽略。如果版本发布以后还会被修改，读者在锁外读它就又成了数据竞争。

**改一处，先猜再运行：** 去掉读线程里的 `std::shared_lock lock(mutex);`。程序在本机通常仍然打印 `broken=0`，但线程检查器会报告一处数据竞争，位置在标准库的 `shared_ptr.h` 里：读线程正在复制指针，写线程同时在替换它。`std::shared_ptr` 的引用计数是线程安全的，但**同一个指针变量**被一边读一边写并不安全。

> 📝 **工程经验**：对照 [Hector 的 Table::Search](https://github.com/Harry-Hz-Zhang/Hector/blob/1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287/src/core/table_impl.cpp#L568-L574)，读锁里只有一个循环，把每一路查询要用的图索引指针复制出来，注释是「同一请求的所有路使用同一代图」。真正的图搜索在锁外进行，可能要几毫秒。另一头在 `src/core/snapshot_impl.cpp` 的 `Table::RebuildDeleted`：重建一张新图可能要几秒，它全部在锁外做完，最后才拿 `std::unique_lock lock(index_mu_)`，在锁里只做 `swap`。这样查询和重建互相只挡对方极短的一瞬间。规律是：**耗时的事在锁外做，锁里只交换指针**。

下一篇：[原子变量](3-atomic.md)
