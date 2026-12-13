# 第 12 章　从四行数据写出一张能查询的向量表

你要在四行数据中找出最近的两行，条件是第一列小于 7。离查询点最近的那一行恰好不符合条件。你可以用这个例子观察，程序在哪一步排除它，为什么后面还有两条结果。

在 CLion 中打开学习工程的根目录，等待 CMake 加载完成。在运行配置中选择 `s12_demo`，打开 [app/main.cpp](app/main.cpp)，点击运行。你应该能在控制台读到下面两行。

```text
c1=6 distance_squared=0.06
c1=4 distance_squared=0.10
```

`c1` 是数据中第一列的名字。我们把这一列叫作标签。`distance_squared` 是距离的平方，数值越小就越近。原始数据和查询取自 [Infinity 源码导读](../source-guide/Infinity.md)里的「四行数据怎样选出两个结果」一节。

## 这一章怎么学

这一章把前面各章学到的东西装进同一张表，分五步完成。**每一步都用同样的四行数据和同一个查询，答案始终是 6 和 4。** 变的是表的内部：怎样存、怎样删、怎样不丢、怎样让多个线程一起用。每一步有自己的目录、自己的库、演示和测试，互不覆盖，你随时可以回头对比两步的代码。

| 步骤 | 讲义 | 加了什么 | 代码目录 | 用到哪一章 |
| ---: | --- | --- | --- | --- |
| 1 | [一张能查询的表](1-first-table.md) | 写入、按标签过滤、按距离排序。多文件工程怎样组织。 | `include/`、`src/`、`app/`、`tests/` | 第 2 至 7 章 |
| 2 | [按列存放，用堆保留前 k 名](2-columns.md) | 一列一个数组；容量为 k 的堆代替完整排序。 | [step2-columns/](step2-columns) | 第 9、10 章 |
| 3 | [主键、删除和更新](3-delete.md) | 主键；删除位图；更新等于追加新行再标记旧行。 | [step3-delete/](step3-delete) | 第 9 章 |
| 4 | [写日志，重启后重放](4-wal.md) | 每次修改先写日志并同步；启动时重放；识别残缺的尾部。 | [step4-wal/](step4-wal) | 第 9 章 |
| 5 | [一个写者，多个读者](5-concurrent.md) | 写锁；原子的已发布行数；并发测试。 | [step5-concurrent/](step5-concurrent) | 第 8 章 |
| | [自己从空目录写一遍、小结、练习和自测](6-yourself.md) | 只给需求和验收输出的章末任务。 | 你自己的目录 | 全部 |

如果你是第一次读多文件工程，第 1 步值得慢慢读，它会带你用调试器跟一次写入和一次查询。第 4 步需要先读过[第 9 章第 4 篇](../09-storage/4-wal.md)，第 5 步需要先读过[第 8 章第 3 篇](../08-concurrency/3-atomic.md)。

每一步的讲义里都说明了它对应 Hector 的哪个文件。五步做完，你写的这张表和 Hector 的一张表在骨架上是一样的，差别在规模和细节。

## 目标和测试

| 目标 | 来自哪一步 | 输出 |
| --- | ---: | --- |
| `s12_demo` | 1 | `c1=6 distance_squared=0.06`、`c1=4 distance_squared=0.10` |
| `s12_filter_test`、`s12_rank_test` | 1 | 不打印，以退出代码 0 表示通过。 |
| `s12_step2_demo` | 2 | 同 `s12_demo`。 |
| `s12_step2_test` | 2 | `filtered=1 none=1 ordered=1 limited=1 zero=1` |
| `s12_step3_demo` | 3 | 修正前是 5 和 4，更新和删除之后回到 6 和 4。 |
| `s12_step3_test` | 3 | `unique=1 updated=1 erased=1 skipped=1 wide=1` |
| `s12_step4_demo` | 4 | 日志 164 字节；两次重启都重放 4 条，答案是 6 和 4。 |
| `s12_step4_test` | 4 | `replayed=1 damaged=1 appended=1 reopened=1` |
| `s12_step5_demo` | 5 | `published=4`，答案是 6 和 4。 |
| `s12_step5_test` | 5 | `published=204 broken=0`，答案是 6 和 4。 |

第 4 步和第 5 步用到了 macOS 和 Linux 才有的系统调用，在 Windows 上没有这四个目标。它们会在系统的临时目录里创建日志文件，运行结束时自己删除。

想一次运行本章的全部测试，在工程根目录执行下面的命令。第一条在项目之外的 `/tmp/cpp-build` 里生成构建规则并编译，第二条只挑名字以 `s12_` 开头的测试。

```bash
cmake -S . -B /tmp/cpp-build -G Ninja && cmake --build /tmp/cpp-build
ctest --test-dir /tmp/cpp-build -R '^s12_' --output-on-failure
```
