# 第 3 篇：原子变量

上一篇：[锁](2-locks.md)

锁能解决问题，但它让线程排队。如果要保护的只是一个整数，有一种更轻的工具。

## 1. 只改一个数，可以不用锁

运行 [s08_counter](atomic/counter.cpp)，结果也是 `rows=5`。

```cpp
std::atomic<int> rows{0};
auto append = [&](int count) {
    // 读旧值和加上 count 是同一次原子操作。这里只需要把数加对。
    rows.fetch_add(count, std::memory_order_relaxed);
};
```

`std::atomic<int>` 是**原子整数**。「原子」的意思是不可分割：调用 `fetch_add` 时，读取旧值、加上数量、写回新值合成了一次操作，别的线程插不进来。如果两次分别加 2 和 3，已经完成的一次加法不会被另一次覆盖。处理器有专门的指令做这件事，不需要让线程停下来排队。

`fetch_add` 的第二个参数 `std::memory_order_relaxed` 先不用管，第 5 节会讲。现在只要知道：**不写第二个参数是最稳妥的选择**，`rows.fetch_add(count)` 一样正确。

### 变量是原子的，不等于每种写法都对

一个常见误解是「变量已经声明成原子整数，分成两句写也一样」。[split.cpp](atomic/split.cpp) 把两种写法放在一起比。

```cpp
for (int i = 0; i < 1'000'000; ++i) {
    const int old = split.load();  // 这一句是原子的。
    split.store(old + 1);          // 这一句也是原子的。但两句之间，别的线程可以插进来。
    whole.fetch_add(1);            // 读旧值和写新值合成了一次操作，插不进来。
}
```

构建并运行 `s08_split`。它的结果每次都不一样，所以没有登记成测试。下面是本机某一次的输出。

```text
split=1212057 whole=2000000
```

`split` 丢了几十万次加法，`whole` 一次也没丢。把第 1 篇的交错表拿来再看一遍就明白了：线程 A 的 `load` 读到 0，线程 B 的 `load` 也读到 0，两个 `store` 各自写回 1。四次操作单独看都是原子的，合起来仍然丢了一次。

这个程序里**没有数据竞争**，线程检查器不会报告它，因为每一次读写都是原子操作。但它的结果是错的。这类错误叫**竞态条件**：程序的正确性取决于线程碰巧怎样交错。检查器查不出竞态条件，只能靠你自己想清楚「哪几步必须合在一起」。

| | 数据竞争 | 竞态条件 |
| --- | --- | --- |
| 是什么 | 两个线程没有协调地访问同一个普通变量，至少一个在写。 | 结果取决于几个操作碰巧怎样交错。 |
| C++ 标准怎么说 | 行为没有任何保证。 | 每一步都有定义，只是整体逻辑不对。 |
| 线程检查器 | 能查出来。 | 查不出来。 |
| 例子 | `s08_bad_race` | `s08_split` 里的 `split` |

> 📝 **工程经验**：「先 `load` 再 `store`」并不总是错的。如果能保证**只有一个线程会写**这个变量，就不存在第二个线程插进来改它的可能，拆成两句是安全的。Hector 的并发位图就是这样写的：`src/common/concurrent_bitmap_impl.cpp` 的 `ConcurrentBitmap::Set` 先 `word.load(std::memory_order_relaxed)` 读出旧值，再 `word.store(old | mask, std::memory_order_release)` 写回，旁边的注释是「只有写者修改块指针，因此写者自己读可以用 relaxed」。它敢这样写，是因为 Hector 用一把写锁保证了任何时刻只有一个写入者（`src/core/table.cppm` 里 `Table` 类的注释写着单写者、多读者）。所以读到这种代码时，要去找「单写者」这个前提是在哪里保证的；自己写的时候，没有这个前提就必须用 `fetch_add`、`fetch_or` 这类一步完成的操作。

## 2. 比较并交换：只有还是旧值时才改

`fetch_add` 能把「读、加、写」合成一步。如果想合成一步的是别的逻辑，比如「如果还没人启动，就由我来启动」，要用一个更通用的操作。运行 [s08_once](atomic/once.cpp)，输出 `winners=1 running=1`。

```cpp
auto start = [&] {
    bool expected = false;  // 我以为它现在是 false。
    // 只有当 running 真的还是 false 时才把它改成 true，「比较」和「改写」是一次完成的。
    // 比较失败时返回 false，并且把 running 当前的值写回 expected。
    if (running.compare_exchange_strong(expected, true)) {
        winners.fetch_add(1);  // 抢到启动权的线程才会走到这里。
    }
};
```

`compare_exchange_strong(expected, desired)` 叫**比较并交换**。它一步完成下面的事。

| `running` 当前的值 | 它做什么 | 返回值 |
| --- | --- | --- |
| 等于 `expected`。 | 把 `running` 改成 `desired`。 | `true` |
| 不等于 `expected`。 | 不改 `running`，把它当前的值写进 `expected`。 | `false` |

两个线程同时调用 `start`，只有一个会看到 `running` 还是 `false` 并把它改成 `true`。另一个比较失败，什么也不做。所以 `winners` 一定是 1。

如果写成 `if (!running.load()) { running.store(true); ... }`，就又成了上一节的拆成两句：两个线程都可能读到 `false`，都以为自己抢到了。

**改一处，先猜再运行：** 把 `std::atomic<bool> running{false};` 的初值改成 `true`。两个线程的比较都失败，输出 `winners=0 running=1`。

> 📝 **工程经验**：这正是真实工程里比较并交换最常见的用途：保证「启动」或「停止」只执行一次。Infinity 的 `WalManager::Stop`（`src/storage/wal/wal_manager_impl.cpp`）开头是 `bool expected = true; bool changed = running_.compare_exchange_strong(expected, false);`，如果 `changed` 为假就打印一句「已经停止」然后返回。这样即使两个线程同时调用 `Stop`，后面那些只能做一次的清理动作也只会执行一遍。同一个仓库的 `src/network/thrift_server_impl.cpp` 启动时用了同样的写法。

## 3. 写好一行以后，怎样告诉另一个线程可以读了？

打开 [publish.cpp](atomic/publish.cpp)，运行 `s08_publish`。这次你会在 `join()` 之前看到程序读取普通变量 `row`。它仍然能正确输出 `row=6`，因为读写双方还有另一种协调方式。

```cpp
int row = 0;
std::atomic<bool> ready{false};

std::thread writer([&] {
    row = 6;
    // 先填好数据，再公布本次写入已经完成。
    ready.store(true, std::memory_order_release);
    ready.notify_one();
});

// 只要标记仍为 false，就继续等。读到上面的 true 后，主线程才能读 row。
ready.wait(false, std::memory_order_acquire);
std::cout << "row=" << row << '\n';
```

写线程先把 6 放进 `row`，然后用 `store(true, ...)` 公布数据已准备好。随后 `notify_one()` 提醒一个可能正在等待的线程。主线程用 `ready.wait(false, ...)` 等标记发生变化，`false` 是需要继续等待的旧值。即使主线程执行到这里时通知早已发出，只要它发现标记已经为真，就无需继续等待。

把 `row` 和 `ready` 分开看就容易了。真正的数据保存在普通整数 `row` 里，原子变量 `ready` 只保存「行已写完」这个事实。写线程负责先写行再发布标记，读线程负责先确认标记再读行。这里还有一个前提，写线程发出标记后不会再改写这一行。

### 一行接一行地发布

真实的表不止一行。[published.cpp](atomic/published.cpp) 把布尔标记换成一个计数：已经发布了几行。读线程不等待、不加锁，只读下标小于这个计数的行。

```cpp
std::array<int, 3> rows{};          // 普通数组。位置事先留好，写线程只往后填。
std::atomic<int> published{0};      // 已经发布了几行。读线程只看下标小于它的行。

std::thread writer([&] {
    for (int i = 0; i < 3; ++i) {
        rows[static_cast<std::size_t>(i)] = (i + 1) * 10;      // 第一步：把这一行写完整。
        published.store(i + 1, std::memory_order_release);     // 第二步：发布「前 i+1 行可以读了」。
    }
});
```

读线程的循环是 `const int count = published.load(std::memory_order_acquire);`，然后处理下标从 `seen` 到 `count - 1` 的行。运行 `s08_published`，输出 `published=3 sum=60`。下面是一种可能的时间线。

| 时刻 | 写线程 | `published` | 读线程 | 读线程能读哪些行 |
| ---: | --- | ---: | --- | --- |
| 1 | 写 `rows[0] = 10`。 | 0 | 读到 `published` 是 0。 | 没有。 |
| 2 | 发布，`published` 变成 1。 | 1 | | |
| 3 | 写 `rows[1] = 20`，写到一半。 | 1 | 读到 `published` 是 1。 | 只有第 0 行。第 1 行正在写，但读线程不会碰它。 |
| 4 | 发布，`published` 变成 2。 | 2 | | |
| 5 | 写 `rows[2] = 30` 并发布。 | 3 | 读到 `published` 是 3。 | 第 0、1、2 行。 |

这个办法能成立，靠的是三个前提，缺一个都不行。

1. **只有一个写线程。** 两个写线程会争着写同一行。
2. **数组的位置事先留好，已发布的行不再修改。** 如果写线程 `push_back` 导致数组搬家，读线程手里的位置就失效了。
3. **先写完，后发布。** 顺序反过来，读线程会读到还没写的行。

**改一处，先猜再运行：** 把写线程循环里的两句对调，先 `published.store(...)` 再写 `rows[...]`。读线程可能读到还是 0 的行，`sum` 就可能小于 60。本机打开 `-O1` 优化把改过的程序运行 200 次，只有 71 次得到 60，其余的结果是 0、30 或者 50。线程检查器每次都报告 `rows` 上的数据竞争。

## 4. 为什么读到新的计数，就一定能看到写好的行？

这一节解释上面两个示例里的 `memory_order_release` 和 `memory_order_acquire`。**第一遍可以只读结论**：不确定的时候不写这个参数，用默认值，一定正确。

先看问题出在哪里。`rows[0] = 10` 和 `published.store(1)` 是写线程里先后执行的两句。读线程读到 `published` 是 1，凭什么断定 `rows[0]` 已经是 10？直觉上「写线程先写了行」就够了，但现代处理器和编译器为了快，允许一个线程的多次写入以别的顺序被另一个线程看到，除非程序明确要求了顺序。

C++ 用一个叫**先行发生**的关系来表达「明确要求了顺序」。如果操作甲先行发生于操作乙，那么乙一定能看到甲的结果。它有三条规则。

1. 同一个线程里，写在前面的语句先行发生于写在后面的语句。
2. 对同一个原子变量，一次带 `release` 的写，先行发生于读到这个值的那次带 `acquire` 的读。
3. 先行发生可以传递：甲先于乙，乙先于丙，那么甲先于丙。

把三条规则套到 `published.cpp` 上。

```text
写线程:  rows[0] = 10  ──(规则 1)──▶  published.store(1, release)
                                              │
                                          (规则 2)
                                              ▼
读线程:                               published.load(acquire) 读到 1  ──(规则 1)──▶  读 rows[0]
```

由规则 3，「写 `rows[0]`」先行发生于「读 `rows[0]`」。两次访问有了明确的先后，就不是数据竞争，读线程一定读到 10。`release` 和 `acquire` 必须成对出现，名字也是这么来的：写的一方「放出」自己之前的全部写入，读的一方「接收」它们。

`memory_order_relaxed` 则不建立这种关系。它只保证这个原子变量自己的读写不会撕裂，不保证读到新值的线程能看见写线程之前写的其他数据。在本机把 `published.cpp` 的两处内存序都换成 `relaxed`，用线程检查器运行五次，五次都报告读 `rows` 那一行有数据竞争。

| 内存序 | 保证什么 | 什么时候用 |
| --- | --- | --- |
| 不写（默认，`seq_cst`） | 所有线程看到的原子操作顺序一致，包含下面两种的全部保证。 | 默认就用它。 |
| `release` 写配 `acquire` 读 | 读到新值的线程能看见写线程在此之前写的所有数据。 | 「先写数据，再发布一个标记或计数」。 |
| `relaxed` | 只保证这个变量自己不出错。 | 单纯的计数、统计，不靠它判断别的数据能不能读。 |

`s08_counter` 用 `relaxed` 是对的：它只关心每次增加都算进去，最后的 `rows.load()` 发生在两次 `join()` 之后，`join` 本身已经建立了先后关系。

什么时候默认值就够了？几乎总是。显式写内存序换来的是某些处理器上少执行一条较慢的指令，只有在每秒执行上百万次的路径上才值得。**先用默认值写对，量出来它确实是瓶颈，再考虑放宽。** 写错内存序的程序在你的机器上可能永远正常，换一种处理器才出错。

> 📝 **工程经验**：Hector 一张表「已经发布了多少行」就是这样一个原子计数，两头各有一句注释把配对关系写了出来。写的一头是 [Table::Publish](https://github.com/Harry-Hz-Zhang/Hector/blob/1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287/src/core/table_impl.cpp#L462-L468)：`published_rows_.fetch_add(added_rows, std::memory_order_release)`。读的一头是 [Table::Search](https://github.com/Harry-Hz-Zhang/Hector/blob/1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287/src/core/table_impl.cpp#L543-L545) 的第一句：`published_rows_.load(std::memory_order_acquire)`，注释是「acquire 与 Publish 的 release 配对：row id < published 的列数据都已可见」。查询全程只用这一次读到的行数，所以一次查询看到的是一个固定的范围，不会查到一半多出几行。`Publish` 里还有一个顺序值得注意：它先增加行数，再给旧行打删除标记，注释是「Upsert 的新行先于旧行的墓碑可见」。更新一行时，读者可能短暂地同时看到新旧两行，但绝不会两行都看不到。第 12 章第 5 步会让你亲手复现这个现象。

下一篇：[任务队列、线程池和取回结果](4-tasks.md)
