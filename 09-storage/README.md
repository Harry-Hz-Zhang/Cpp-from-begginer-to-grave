# 第 9 章　数据库怎样把一行数据保存下来？

这一章只研究一件事。你把一条记录的分数从 4 改成 6，程序关掉再打开，凭什么还记得 6？

要回答它，得先弄清四件更小的事：数据在内存里怎样摆放，数据怎样变成文件里的字节，多个读者和写者同时工作时各自看到什么，以及程序在任何一刻突然断电以后怎样把数据找回来。这四件事正好对应下面四篇讲义。

这一章的目标是练习读写字节和管理数据的寿命。事务、多版本这些数据库概念，第一遍有印象就够了；预写日志那一篇请认真做完，它是读懂 Hector 持久化代码的前提。

| 顺序 | 讲义 | 这一篇回答什么问题？ | 第一遍怎么读？ |
| --- | --- | --- | --- |
| 1 | [数据在内存里怎样摆放](1-layout.md) | 一行的几个值必须挨在一起吗？怎样用一个数找到一行？内存不够时把哪一块换出去？ | 必读，缓冲池一节可以略读。 |
| 2 | [把数据变成文件里的字节](2-bytes.md) | 文件里的四个字节是什么意思？300 怎样拆成两个字节？写文件的函数会失败吗？ | 必读。 |
| 3 | [谁能看见这次修改](3-txn.md) | 写了一半的修改别人看得见吗？两个查询为什么读到不同的值？ | 理解即可。 |
| 4 | [断电以后怎样把数据找回来](4-wal.md) | 调用了写函数，数据就在磁盘上了吗？只写了半条记录怎么办？ | 必读，这是本章的重点。 |
| 5 | [读真实工程、小结、练习和自测](5-summary.md) | 学完这一章应该会什么？ | 小结和自测必读。 |

## 开始之前要知道的三件事

**每个示例都是一个独立的小程序。** 表格里以 `s09_` 开头的名字是它在 CLion 右上角下拉框里的目标名。选中以后点绿色三角运行。

**讲义里的「改一处」实验，做完以后请把代码改回原样。** 每个示例都有一条自动测试按原来的输出核对，不改回去测试就会失败。这句提醒全章只说这一次。

**有些示例会真的在磁盘上创建文件。** 它们只把文件写在系统的临时目录里（`std::filesystem::temp_directory_path()` 返回的那个目录），并且在结束之前自己删掉，不会在你的工程目录里留下任何东西。

## 为什么这一章用 C 风格的文件函数

你在别的资料里可能见过 `std::ofstream` 这样的 C++ 文件流。这一章的多数示例改用 `std::fopen`、`std::fwrite`、`std::fflush` 这一组来自 C 语言的函数，原因有两个。第一，这一组函数把「写进程序自己的缓冲区」和「交给操作系统」分成了两个看得见的调用，正好用来讲清楚数据落盘要过几道关。第二，Hector 的日志实现用的就是这一组函数，学完可以直接对照。文件流在几个只需要「把整个文件读进来」的地方仍然会用到。

## 示例目录

| 目标名 | 源文件 | 输出 | 在哪一篇讲 |
| --- | --- | --- | --- |
| `s09_columns` | [layout/columns.cpp](layout/columns.cpp) | `id=6 kept=3` | 第 1 篇 |
| `s09_row_id` | [layout/row_id.cpp](layout/row_id.cpp) | `segment=2 offset=9` | 第 1 篇 |
| `s09_pin` | [buffer/pin.cpp](buffer/pin.cpp) | `users=1 2 1 0` | 第 1 篇 |
| `s09_evict` | [buffer/evict.cpp](buffer/evict.cpp) | 换出第 2 块、再换出第 1 块，最后池里是 4 和 3 | 第 1 篇 |
| `s09_text` | [files/text.cpp](files/text.cpp) | `row=6 score=5` | 第 2 篇 |
| `s09_file` | [files/file.cpp](files/file.cpp) | `second=6` | 第 2 篇 |
| `s09_encode` | [binary/encode.cpp](binary/encode.cpp) | `low=44 high=1` | 第 2 篇 |
| `s09_decode` | [binary/decode.cpp](binary/decode.cpp) | `rows=300 6 bytes=4` | 第 2 篇 |
| `s09_raw_file` | [binary/raw_file.cpp](binary/raw_file.cpp) | 12 个十六进制字节，再读回 `id=300 values=1.5 -2` | 第 2 篇 |
| `s09_transaction` | [txn/transaction.cpp](txn/transaction.cpp) | `draft=6 rolled_back=4 committed=6` | 第 3 篇 |
| `s09_visibility` | [txn/visibility.cpp](txn/visibility.cpp) | `at10=1 at12=0` | 第 3 篇 |
| `s09_versions` | [txn/versions.cpp](txn/versions.cpp) | `at10=4`、`at12=6`、`at15=6` | 第 3 篇 |
| `s09_snapshot_read` | [txn/snapshot_read.cpp](txn/snapshot_read.cpp) | 提交之前新旧读者都读到 4，提交之后新读者读到 6 | 第 3 篇 |
| `s09_wal` | [recovery/wal.cpp](recovery/wal.cpp) | `log=6 page=4` | 第 4 篇 |
| `s09_checkpoint` | [recovery/checkpoint.cpp](recovery/checkpoint.cpp) | `page=6 through=2` | 第 4 篇 |
| `s09_replay` | [recovery/replay.cpp](recovery/replay.cpp) | `replayed=1 value=9` | 第 4 篇 |
| `s09_log_file` | [recovery/log_file.cpp](recovery/log_file.cpp) | `apply=3 value=9` | 第 4 篇 |
| `s09_record` | [recovery/record.cpp](recovery/record.cpp) | 一条 17 字节的日志记录 | 第 4 篇 |
| `s09_durable` | [recovery/durable.cpp](recovery/durable.cpp) | 文件长度依次是 0、17、17 | 第 4 篇 |
| `s09_torn` | [recovery/torn.cpp](recovery/torn.cpp) | 五种文件状态各能恢复到第几条 | 第 4 篇 |
| `s09_recover` | [recovery/recover.cpp](recovery/recover.cpp) | 扫描、截短、继续追加 | 第 4 篇 |
| `s09_rename` | [recovery/rename.cpp](recovery/rename.cpp) | 改名前读到旧检查点，改名后读到新检查点 | 第 4 篇 |

最后五个示例共用一个头文件 [recovery/log_format.h](recovery/log_format.h)，里面是日志记录的编码和扫描函数。`s09_durable` 和 `s09_rename` 用到了 macOS 和 Linux 才有的系统调用，在 Windows 上不会出现这两个目标。

想一次运行本章的全部测试，可以在工程根目录的终端执行下面两条命令。第一条在项目之外的 `/tmp/cpp-build` 里生成构建规则并编译，第二条只挑名字以 `s09_` 开头的测试运行。

```bash
cmake -S . -B /tmp/cpp-build -G Ninja && cmake --build /tmp/cpp-build
ctest --test-dir /tmp/cpp-build -R '^s09_' --output-on-failure
```
