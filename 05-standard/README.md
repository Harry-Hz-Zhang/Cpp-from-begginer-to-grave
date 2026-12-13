# 第 5 章　标准库怎样管理一批记录？

前几章里，一组数据都放在固定长度的数组里，长度要在写代码时就定下来。真实的数据库在运行时才知道一张表有多少行、一次查询命中了多少条。C++ 的标准库提供了一批现成的**容器**来存放数量不定的数据，又提供了一批**算法**来查找、筛选和排序。这一章教你用它们。

数据库里说的「向量」是一串有业务意义的坐标。C++ 里的 `std::vector` 是能改变长度的连续数组，它可以装坐标，也可以装行号、字符串甚至另一批数组。两个词碰巧同名，读代码时先分清手里的一组数代表一条记录还是许多条记录。

讲义分成六篇，这一页是目录。

| 顺序 | 讲义 | 这一篇回答什么问题？ | 第一遍怎么读？ |
| --- | --- | --- | --- |
| 1 | [把一批数据放进容器](1-containers.md) | 怎样选容器？`size` 和 `capacity` 差在哪里？`push_back` 和 `emplace_back` 差在哪一步？ | 必读。 |
| 2 | [遍历与删除](2-traversal.md) | 迭代器是什么？边遍历边删除为什么容易出错？迭代器什么时候失效？ | 必读。 |
| 3 | [按键查找](3-lookup.md) | 哈希表和有序表怎样选？怎样用自己的结构体当键？ | 必读。 |
| 4 | [筛选、排序与取前几名](4-algorithm.md) | lambda 到底是什么？怎样只取最近的 k 条？ | 必读。取前几名是向量检索的核心操作。 |
| 5 | [文件、目录与计时](5-files.md) | 怎样读写文件？怎样创建目录？怎样量一段代码的耗时？ | 文件读写必读，其余理解即可。 |
| 6 | [读真实工程、小结、练习和自测](6-summary.md) | 学完这一章应该会什么？ | 小结和自测必读。 |

## 开始之前要知道的三件事

**每个例子顶部的几条 `#include` 告诉你它用到了哪些头文件。** 每种容器都有自己的头文件，例如用 `std::vector` 要写 `#include <vector>`。

**讲义里的「改一处」实验，做完以后请把代码改回原样。** 本章的测试会逐行核对原来的输出。例如 `s05_sequence` 把 4 改成 9 以后会显示 `3 2 9`，撤销修改以后应该重新看到 `3 2 4`。这句提醒全章只说这一次。

**想自己新建练习文件时**，做法和第 2 章相同：在本章的 [CMakeLists.txt](CMakeLists.txt) 末尾加三行，[第 1 章的动手练习](../01-clion/workshop.md)第 3 步有图文说明。

## 面对一批数据，怎样选容器？

先问自己接下来最常做什么。下面每一行都在处理整数，但是需要保留的信息不同。

| 我想做什么？ | 可以先试哪一种类型？ | 放入 9、2、9 以后能观察到什么？ |
| --- | --- | --- |
| 每行固定有三个坐标。 | `std::array<int, 3>` 把长度写进类型。 | 三个位置依次是 9、2、9，不能再添加第四个坐标。 |
| 我会陆续收到更多行号。 | `std::vector<int>` 能在末尾添加元素。 | 三个值都保留，下标 1 对应 2。 |
| 我要在队伍的两头添加和删除。 | `std::deque<int>` 两头都能快速进出。 | 三个值都保留，还可以在 9 的前面再放一个数。 |
| 我只想知道出现过哪些行号。 | `std::set<int>` 对键去重，并且按从小到大的顺序排列。 | 遍历会读到 2、9。 |
| 我只想快速判断某个行号有没有出现过。 | `std::unordered_set<int>` 去重但不排序，判断更快。 | 能问出 9 出现过、5 没出现过，遍历顺序不确定。 |
| 我想统计每个行号出现几次。 | `std::map<int, int>` 或者 `std::unordered_map<int, int>` 把编号和次数配成一项。 | 每收到一个编号就把对应次数加一，最后 2 出现一次，9 出现两次。 |
| 我想让先提交的任务先执行。 | `std::queue<int>` 先取出最早放入的任务。 | 取出的顺序是 9、2、9。 |
| 我想先淘汰距离最大的候选。 | `std::priority_queue<int>` 默认把最大的数放到队首。 | 依次取出时会得到 9、9、2。 |

拿不准的时候先用 `std::vector`。它的元素连续存放，处理器读起来最快，绝大多数场景都够用。

遇到 `std::vector<int> ids;` 这样的声明，请分三段读。两个冒号左边的 `std` 是标准库的命名空间。`vector<int>` 表示一个存整数的动态数组，尖括号里写元素的类型。右边的 `ids` 是这个数组的名字。尖括号的来历要到第 6 章讲模板时才解释，现在先当成「容器名后面用尖括号写明里面装什么」。稍后看到 `ids.size()`，点号表示向这个数组询问当前装了多少个元素，这是第 4 章讲过的成员函数调用。

> 📝 **工程经验**：真实工程选容器的顺序是「先 `vector`，有明确理由再换别的」。原因是连续内存对处理器的缓存最友好，一个哪怕要做线性查找的小 `vector`，实际速度也常常快过结构精巧的树或者链表。Hector 的核心数据几乎全放在 `std::vector` 里，只有在确实需要按键查找时才用哈希表，例如倒排索引的 `std::unordered_map<uint32_t, PostingList> lists_;`（`src/index/inverted.cppm`）。

## 示例目录

### 第 1 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [rows/initialize.cpp](rows/initialize.cpp) | `s05_initialize` | 圆括号和大括号创建的数组一样吗？ | `3 7`、`2 3` 两行 |
| [rows/sequence.cpp](rows/sequence.cpp) | `s05_sequence` | 两条记录各三个坐标，哪个数表示行数？ | `3 2 4` |
| [rows/capacity.cpp](rows/capacity.cpp) | `s05_capacity` | 留出十个位置后，有几行可以读？ | `0 1 3` |
| [rows/append.cpp](rows/append.cpp) | `s05_append` | 列名和数值怎样成对放进去？ | `price 7`、`stock 3` 两行 |
| [rows/emplace.cpp](rows/emplace.cpp) | `s05_emplace` | `push_back` 和 `emplace_back` 差在哪一步？ | `construct move \| construct` |
| [rows/deque.cpp](rows/deque.cpp) | `s05_deque` | 两头都要添加和删除时用什么？ | `3 5 2` |
| [rows/view.cpp](rows/view.cpp) | `s05_view` | 谁负责保存列名？ | `title Title` |
| [rows/string_ops.cpp](rows/string_ops.cpp) | `s05_string_ops` | 怎样从文件名里取出序号？ | `1 000042 42 1` |

### 第 2 篇和第 3 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [traversal/iterator.cpp](traversal/iterator.cpp) | `s05_iterator` | 走完三个位置，为什么要检查四次？ | 最后一行是 `id=6 total=12` |
| [traversal/erase.cpp](traversal/erase.cpp) | `s05_erase` | 删除相邻的 7 和 8 时怎样避免跳过 8？ | `2`、`4` 两行 |
| [traversal/fifo.cpp](traversal/fifo.cpp) | `s05_fifo` | 先到的任务一定先做吗？ | `task=9 left=1`、`task=2 left=0` |
| [lookup/dictionary.cpp](lookup/dictionary.cpp) | `s05_dictionary` | 查一个不存在的列名，表会多出一列吗？ | `1 0 2` |
| [lookup/entry.cpp](lookup/entry.cpp) | `s05_entry` | 找到一项以后怎样读键和值？ | `price=1 0 1 0` |
| [lookup/deduplicate.cpp](lookup/deduplicate.cpp) | `s05_deduplicate` | 同一条记录出现在两份名单里怎么办？ | `2 5 9` |
| [lookup/seen.cpp](lookup/seen.cpp) | `s05_seen` | 怎样最快判断一个编号出现过没有？ | `10 10 0` |
| [lookup/binding.cpp](lookup/binding.cpp) | `s05_binding` | 怎样给一对值分别起名字？ | `7 2` |
| [lookup/hash_key.cpp](lookup/hash_key.cpp) | `s05_hash_key` | 怎样用自己的结构体当哈希表的键？ | `1 0` |

### 第 4 篇和第 5 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [algorithm/predicate.cpp](algorithm/predicate.cpp) | `s05_predicate` | 筛选函数前面的方括号是什么？ | `2` |
| [algorithm/functor_vs_lambda.cpp](algorithm/functor_vs_lambda.cpp) | `s05_functor_vs_lambda` | lambda 和函数对象是什么关系？ | `2 2 44` |
| [algorithm/capture_this.cpp](algorithm/capture_this.cpp) | `s05_capture_this` | 成员函数里的 lambda 怎样用到成员？ | `2` |
| [algorithm/capture_init.cpp](algorithm/capture_init.cpp) | `s05_capture_init` | 方括号里写等号是在做什么？ | `01 7 1` |
| [algorithm/order.cpp](algorithm/order.cpp) | `s05_order` | 距离相同时谁排在前面？ | `2 7 1` |
| [algorithm/partial.cpp](algorithm/partial.cpp) | `s05_partial` | 只要最小的两个，要全部排序吗？ | `1 4`、`2` 两行 |
| [algorithm/nth.cpp](algorithm/nth.cpp) | `s05_nth` | 怎样只找出第三小的数？ | `7 1` |
| [algorithm/distinct.cpp](algorithm/distinct.cpp) | `s05_distinct` | 排序以后，去重为什么还要再删一次？ | 第一行是 `size=4 kept=2` |
| [algorithm/lower.cpp](algorithm/lower.cpp) | `s05_lower` | 想从第 5 行开始读，偏偏没有第 5 行怎么办？ | 三行，见讲义 |
| [algorithm/lower_struct.cpp](algorithm/lower_struct.cpp) | `s05_lower_struct` | 结构体数组怎样二分查找？ | `4 1.5 1` |
| [algorithm/heap.cpp](algorithm/heap.cpp) | `s05_heap` | 为什么先看到最大的距离？ | `9 4` |
| [algorithm/min_queue.cpp](algorithm/min_queue.cpp) | `s05_min_queue` | 怎样让优先队列先交出最小的？ | `1 2` |
| [algorithm/heap_on_vector.cpp](algorithm/heap_on_vector.cpp) | `s05_heap_on_vector` | 怎样始终留住最近的两个？ | `1 3` |
| [algorithm/mask.cpp](algorithm/mask.cpp) | `s05_mask` | 一个整数如何记住多行是否可见？（选读） | `10 1` |
| [files/text_file.cpp](files/text_file.cpp) | `s05_text_file` | 怎样把文字写进文件再读回来？ | `rows=3 [name cat]` |
| [files/binary_file.cpp](files/binary_file.cpp) | `s05_binary_file` | 怎样原样读写三个 `float`？ | `12 12 4` |
| [files/directory.cpp](files/directory.cpp) | `s05_directory` | 怎样创建目录、列出文件？ | `created 1 0 0` |
| [files/elapsed.cpp](files/elapsed.cpp) | `s05_elapsed` | 怎样量一段代码的耗时？ | `at least 20ms: 1` |

读完这一页，请打开[第 1 篇：把一批数据放进容器](1-containers.md)。
