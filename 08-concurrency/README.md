# 第 8 章　两个线程一起工作，怎样把答案算对？

先想一张空表。第一批插入 2 行，第二批插入 3 行。两批都完成时，表里应该有 5 行。如果两个线程都在更新行数，程序怎么保证这个答案？

这一章分成五篇。前两篇是必读的基础：学会判断两个线程有没有在使用同一份数据，以及怎样用锁保护它。后面三篇可以按需要读。

| 篇目 | 回答什么问题 | 你会亲手看到什么 |
| --- | --- | --- |
| [第 1 篇：线程，以及它带来的第一个问题](1-threads.md) | 线程是什么？两个线程不加保护地改同一个数会怎样？ | 两百万次加法只剩一百万出头；线程检查器的报告；忘记 `join` 的程序被终止。 |
| [第 2 篇：锁](2-locks.md) | 怎样让一组操作不被打断？两把锁为什么会卡住？ | 加锁后的交错表；一个真的卡住的死锁；读写真正并发的读写锁。 |
| [第 3 篇：原子变量](3-atomic.md) | 只改一个数能不能不加锁？写好的一行怎样告诉读者？ | 「原子变量拆成两句」照样丢数据；发布计数的时间线；内存序的规则。 |
| [第 4 篇：任务队列、线程池和取回结果](4-tasks.md) | 线程没事做的时候怎样等？怎样拿回计算结果？ | 一次丢失的通知；五十行的线程池；`promise` 和 `future`。 |
| [第 5 篇：真实服务里的线程、小结、练习和自测](5-service.md) | 服务端代码里没有 `std::thread`，并发从哪里来？ | Hector 一次写入的时间线；Infinity 的任务调度器。 |

## 怎样运行本章的示例

在 CLion 中打开任何一个示例文件，点击 `main` 左边的绿色三角就能运行。想在终端里一次运行全部测试，可以在工程根目录执行下面的命令。第一条在项目之外的 `/tmp/cpp-build` 里生成构建规则并编译，第二条只挑名字以 `s08_` 开头的测试运行。

```bash
cmake -S . -B /tmp/cpp-build -G Ninja && cmake --build /tmp/cpp-build
ctest --test-dir /tmp/cpp-build -R '^s08_' --output-on-failure
```

## 示例目录

下面这些示例是正确的程序，都参加默认构建。除了 `s08_split`，每一个都登记成了测试。

| 目标 | 文件 | 输出 | 讲义 |
| --- | --- | --- | --- |
| `s08_join` | [threads/join.cpp](threads/join.cpp) | `sum=10` | 第 1 篇 |
| `s08_jthread` | [threads/jthread.cpp](threads/jthread.cpp) | `sum=10` | 第 1 篇 |
| `s08_capture` | [threads/capture.cpp](threads/capture.cpp) | `total=7` | 第 1 篇 |
| `s08_local` | [threads/local.cpp](threads/local.cpp) | `visits=2 1` | 第 1 篇 |
| `s08_mutex` | [locks/mutex.cpp](locks/mutex.cpp) | `rows=5` | 第 2 篇 |
| `s08_transfer` | [locks/transfer.cpp](locks/transfer.cpp) | `a=10 b=10` | 第 2 篇 |
| `s08_readers` | [locks/readers.cpp](locks/readers.cpp) | `total=12` | 第 2 篇 |
| `s08_rw` | [locks/rw.cpp](locks/rw.cpp) | `rows=20000 broken=0` | 第 2 篇 |
| `s08_snapshot` | [locks/snapshot.cpp](locks/snapshot.cpp) | `old=4 new=6` | 第 2 篇 |
| `s08_swap` | [locks/swap.cpp](locks/swap.cpp) | `version=1000 broken=0` | 第 2 篇 |
| `s08_counter` | [atomic/counter.cpp](atomic/counter.cpp) | `rows=5` | 第 3 篇 |
| `s08_split` | [atomic/split.cpp](atomic/split.cpp) | 每次不同，例如 `split=1212057 whole=2000000` | 第 3 篇 |
| `s08_once` | [atomic/once.cpp](atomic/once.cpp) | `winners=1 running=1` | 第 3 篇 |
| `s08_publish` | [atomic/publish.cpp](atomic/publish.cpp) | `row=6` | 第 3 篇 |
| `s08_published` | [atomic/published.cpp](atomic/published.cpp) | `published=3 sum=60` | 第 3 篇 |
| `s08_queue` | [tasks/queue.cpp](tasks/queue.cpp) | `task=6` | 第 4 篇 |
| `s08_wakeup` | [tasks/wakeup.cpp](tasks/wakeup.cpp) | `no predicate: timeout`、`with predicate: task=6` | 第 4 篇 |
| `s08_drain` | [tasks/drain.cpp](tasks/drain.cpp) | `task=6`、`task=9`、`stopped` | 第 4 篇 |
| `s08_pool` | [tasks/pool.cpp](tasks/pool.cpp) | `sum=30` | 第 4 篇 |
| `s08_promise` | [tasks/promise.cpp](tasks/promise.cpp) | `squared=25` | 第 4 篇 |
| `s08_future` | [tasks/future.cpp](tasks/future.cpp) | `squared=25` | 第 4 篇 |
| `s08_schedule` | [tasks/schedule.cpp](tasks/schedule.cpp) | `squares: 1 4 9 16` | 第 4 篇 |
| `s08_merge` | [tasks/merge.cpp](tasks/merge.cpp) | `nearest=2` | 第 4 篇 |

## 故意写错的示例

`errors/` 目录里的程序是故意写错的，用来让你亲眼看到错误的样子。它们**不参加默认构建，也不参加测试**，要指名构建，例如 `cmake --build /tmp/cpp-build --target s08_bad_race`。这几个目标只在 macOS 和 Linux 上提供。

| 目标 | 文件 | 你会看到什么 | 讲义 |
| --- | --- | --- | --- |
| `s08_bad_race` | [errors/race.cpp](errors/race.cpp) | 两百万次加法的结果每次不同，本机约一百万。 | 第 1 篇 |
| `s08_bad_race_tsan` | 同上，带线程检查器 | `WARNING: ThreadSanitizer: data race`，指向第 9 行。 | 第 1 篇 |
| `s08_bad_forget` | [errors/forget.cpp](errors/forget.cpp) | `libc++abi: terminating`，退出码 134。 | 第 1 篇 |
| `s08_bad_dangling_capture` | [errors/dangling_capture.cpp](errors/dangling_capture.cpp) | 地址检查器报告 `stack-use-after-return`。 | 第 1 篇 |
| `s08_bad_deadlock` | [errors/deadlock.cpp](errors/deadlock.cpp) | 程序卡住不退出，按 Ctrl+C 结束。 | 第 2 篇 |

学完这一章，[第 9 章](../09-storage/README.md)会用到这里的「先写好再发布」，[第 12 章](../12-mini-engine/README.md)的第 5 步会让你给一张小表加上写锁和发布计数。
