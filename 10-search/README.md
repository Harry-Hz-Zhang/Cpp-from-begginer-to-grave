# 第 10 章　向量数据库怎样找到相似的行？

给你四个数 0、6、3、9，哪个离 4 最近？你大概一眼就能看出答案是 3。数据库收到几百万行、每行几百个数时，也要回答类似的问题。我们先把「近」算出来，再看看少比较几行会有什么代价。

这一章分成六篇。前三篇是基础，建议按顺序读。第 4 篇是本章最难的部分，讲分层近邻图怎样建出来，需要拿纸笔跟着走。

| 篇目 | 回答什么问题 | 你会亲手看到什么 |
| --- | --- | --- |
| [第 1 篇：怎样给两个向量打分](1-distance.md) | 距离平方、内积、余弦各怎么算？一条指令怎样同时算四个数？ | 逐维累加的过程；NEON 循环和它的尾巴；用函数指针选实现。 |
| [第 2 篇：结果里应该有哪些行](2-ranking.md) | 怎样只保留前 K 名？哪些行有资格参与查询？ | 容量为 2 的堆怎样淘汰；发布、删除、过滤三个条件；分桶漏掉答案。 |
| [第 3 篇：沿着图找近邻](3-graph.md) | 图搜索为什么会漏掉最近的点？分层有什么用？ | 贪心搜索卡在局部最优；用队列把候选留住；从上层进入下层。 |
| [第 4 篇：分层近邻图是怎样建出来的](4-hnsw.md) | 层数怎么定？搜索保留几个候选？新点怎样连边？ | 一千次抽签的分布；`ef` 取 1 和 2 的差别；八个点逐个插入的全过程。 |
| [第 5 篇：量化、稀疏向量和结果融合](5-compress-fusion.md) | 怎样省内存？只有几个位置有值怎么办？两份排名怎么合？ | 量化后重排；倒排索引记分；一篇从未排第一的文章赢了。 |
| [第 6 篇：读真实工程、小结、练习和自测](6-summary.md) | 这些东西在 Hector 和 Infinity 的哪里？ | 一条七站的阅读路线。 |

## 怎样运行本章的示例

第一次学时，请在 CLion 的运行配置里选 `s10_l2`，打开 [l2.cpp](01-distance/l2.cpp)，在 `sum += diff * diff;` 这一行设置断点。调试器停下时，这行还没有执行。你可以先猜 `sum` 会变成几，再单步执行这一行。

每个文件都能单独运行。原有的示例在结尾用 `return` 报告结果：0 表示结果符合本题预期，1 表示结果和预期不一致。你主动改动输入后，可以先在纸上算出新答案，核对控制台打印的数。末尾的检查仍按原题计算，做完请还原输入，再确认程序以 0 结束。

本章的每个测试除了看退出代码，还会核对**整段输出**的文字。所以改动了打印的内容或者中间结果，即使最后答案碰巧没变，测试也会失败。这是为了防止「答案对了，过程错了」。想一次运行全部测试，在工程根目录执行下面的命令。

```bash
cmake -S . -B /tmp/cpp-build -G Ninja && cmake --build /tmp/cpp-build
ctest --test-dir /tmp/cpp-build -R '^s10_' --output-on-failure
```

## 示例目录

| 目标 | 文件 | 输出的要点 | 讲义 |
| --- | --- | --- | --- |
| `s10_l2` | [01-distance/l2.cpp](01-distance/l2.cpp) | 两维各贡献 9 和 16，距离平方 25。 | 第 1 篇 |
| `s10_dot` | [01-distance/dot.cpp](01-distance/dot.cpp) | 内积 10。 | 第 1 篇 |
| `s10_cosine` | [01-distance/cosine.cpp](01-distance/cosine.cpp) | 余弦相似度 0.8。 | 第 1 篇 |
| `s10_neon` | [01-distance/neon.cpp](01-distance/neon.cpp) | 普通循环和分组计算都得到 14。 | 第 1 篇 |
| `s10_neon_loop` | [01-distance/neon_loop.cpp](01-distance/neon_loop.cpp) | 两种累加顺序的结果相差约千万分之二。 | 第 1 篇 |
| `s10_dispatch` | [01-distance/dispatch.cpp](01-distance/dispatch.cpp) | 两种实现都算得 55。 | 第 1 篇 |
| `s10_flat` | [02-ranking/flat.cpp](02-ranking/flat.cpp) | 最近的是 2 号行。 | 第 2 篇 |
| `s10_top_k` | [02-ranking/top_k.cpp](02-ranking/top_k.cpp) | 淘汰 0 号和 3 号，留下 2 号和 1 号。 | 第 2 篇 |
| `s10_filter` | [02-ranking/filter.cpp](02-ranking/filter.cpp) | 只有 2 号行能参与。 | 第 2 篇 |
| `s10_buckets` | [02-ranking/buckets.cpp](02-ranking/buckets.cpp) | 查一组得到 1，查两组得到 6。 | 第 2 篇 |
| `s10_greedy` | [03-graph/greedy.cpp](03-graph/greedy.cpp) | 停在 1 号点。 | 第 3 篇 |
| `s10_frontier` | [03-graph/frontier.cpp](03-graph/frontier.cpp) | 依次访问 0、1、2、3、4。 | 第 3 篇 |
| `s10_layers` | [03-graph/layers.cpp](03-graph/layers.cpp) | 上层走到 3，下层找到 4。 | 第 3 篇 |
| `s10_level` | [03-graph/level.cpp](03-graph/level.cpp) | 一千个点里 753 个只在第 0 层。 | 第 4 篇 |
| `s10_bounded` | [03-graph/bounded.cpp](03-graph/bounded.cpp) | `ef=1` 停在 1 号点，`ef=2` 找到 4 号点。 | 第 4 篇 |
| `s10_prune` | [03-graph/prune.cpp](03-graph/prune.cpp) | 裁剪规则留下坐标 1 和 −3。 | 第 4 篇 |
| `s10_insert` | [03-graph/insert.cpp](03-graph/insert.cpp) | 四个时刻的整张图，以及一次查询。 | 第 4 篇 |
| `s10_int8` | [04-quantization/int8.cpp](04-quantization/int8.cpp) | −2.34 量化成 −23 格。 | 第 5 篇 |
| `s10_rerank` | [04-quantization/rerank.cpp](04-quantization/rerank.cpp) | 重排后第一名是 1 号行。 | 第 5 篇 |
| `s10_overlap` | [05-sparse/overlap.cpp](05-sparse/overlap.cpp) | 稀疏内积 15。 | 第 5 篇 |
| `s10_inverted` | [05-sparse/inverted.cpp](05-sparse/inverted.cpp) | 三行的分数是 6、1、6。 | 第 5 篇 |
| `s10_rrf` | [06-fusion/rrf.cpp](06-fusion/rrf.cpp) | 合并后的第一名是 B。 | 第 5 篇 |
| `s10_maxsim` | [06-fusion/maxsim.cpp](06-fusion/maxsim.cpp) | 文档总分 9。 | 第 5 篇 |
| `s10_recall` | [06-fusion/recall.cpp](06-fusion/recall.cpp) | 召回率 80%。 | 第 5 篇 |

第 4 篇的四个示例共用头文件 [03-graph/small_hnsw.h](03-graph/small_hnsw.h)。`s10_neon` 和 `s10_neon_loop` 使用 Arm 处理器的 NEON 指令，只在 Arm 机器（包括 M 系列的 Mac）上才有这两个目标；`s10_dispatch` 在任何机器上都能构建。

学完这一章，[第 12 章](../12-mini-engine/README.md)会把距离、前 K 名的堆和过滤装进一张真正能增删查的小表。
