# 第 5 章第 6 篇　读真实工程、小结、练习和自测

## 读真实工程

这一段第一遍学习时可以跳过。下面四处真实代码只用到本章的知识，按从易到难的顺序排列。

1. **Hector 的 `src/common/types.cppm`。** 找到 `SparseVector` 和 `SparseVectorView`。前者用两个 `std::vector` 分别保存非零坐标的位置和值，后者用两段 `std::span` 借用这些数组。想一想：复制一个视图会不会把所有坐标再复制一遍？答案是不会，视图里只有起点和长度，所以原数组必须活得足够久。
2. **Hector 的 `src/core/table_impl.cpp`。** 找到 `row.fields.reserve(columns.size());` 和它下面循环里的 `row.fields.emplace_back(...)`。对照第 1 篇，说出为什么先 `reserve`，以及 `emplace_back` 的两个实参分别用来构造什么。再找 `columns.erase(std::unique(...), columns.end());`，把它拆成第 4 篇 `distinct.cpp` 里的两步。
3. **Hector 的 `src/core/fusion_impl.cpp`。** 读 `Fuse` 函数的后半段。它先定义比较器 `better`，再调用 `std::partial_sort`，最后 `resize`。对照第 4 篇的 `order.cpp` 和 `partial.cpp`，说出「同分按行号升序」这条规则为什么不能省。
4. **Hector 的 `src/index/top_k.cppm`。** 读 `TopK` 类的 `Push` 和 `Take`。对照第 4 篇的 `heap_on_vector.cpp`，在纸上写出距离 4、9、1 依次进来时，容量为 2 的堆里有哪些数。答案是先后为「4」「9、4」「4、1」。`Take` 后面的 `&&` 是第 6 章的内容，现在可以先忽略。

Infinity 里可以对照的位置是 `src/planner/optimizer/index_scan/filter_expression_push_down.cppm`。找到 `MatchCacheKey` 和 `MatchCacheKeyHash`，对照第 3 篇的 `hash_key.cpp`，指出相等比较和哈希函数分别在哪里。

## 本章小结

1. 拿不准用什么容器时先用 `std::vector`。它的元素连续存放，`size()` 是已有元素的个数，`capacity()` 是不扩容的前提下能装的个数；`reserve` 只改容量，`resize` 改的是元素个数。（必须掌握）
2. 迭代器代表容器里的一个位置，`begin()` 指向第一个元素，`end()` 指向最后一个元素之后的空位，不能读取。范围循环是「从 `begin()` 走到 `end()`」的简写。（必须掌握）
3. 修改容器可能让已有的迭代器、指针和引用失效。`vector` 扩容时全部失效；遍历时删除要写成 `it = ids.erase(it);`，或者直接用 `std::erase_if`。（必须掌握）
4. `unordered_map` 按键查找最快但不保证顺序，`map` 按键有序。用方括号访问不存在的键会悄悄新建一项，只想查询时用 `find` 或者 `contains`。（必须掌握）
5. lambda 就是编译器替你写的一个带 `operator()` 的小类，方括号里捕获的变量是它的成员。按值捕获在创建时复制，按引用捕获直接使用外面的变量，后者要保证变量活得比 lambda 久。（必须掌握）
6. 排序的比较器回答「左边应该排在右边前面吗」，同一个元素和自己比必须返回假，并列的情况要用第二条规则分出先后。（必须掌握）
7. 只要最好的 k 个时不必全部排序：`partial_sort` 排好前 k 个，`nth_element` 只把第 k 个放到位，数据陆续到来时用堆。（必须掌握，这是向量检索的核心操作。）
8. 用自己的结构体当哈希表的键，要补上 `operator==` 和一个算哈希值的函数对象，两者必须保持一致。（理解即可）
9. `ofstream` 写文件，`ifstream` 读文件，用法与 `cout`、`cin` 相同；二进制模式下用 `write` 和 `read` 原样读写字节；打开以后要检查是否成功。（理解即可）
10. `[this]` 捕获和初始化捕获、三个模板实参的优先队列、`std::filesystem` 和 `std::chrono` 的具体函数名。（第一遍可以跳过，读到时回来查。）

## 动手练习

每道练习都要自己新建 `.cpp` 文件，并且在本章的 [CMakeLists.txt](CMakeLists.txt) 末尾登记目标。前三道是选型练习：先自己决定用哪种容器，再动手写。

**练习 1：统计每个词出现了几次。** 新建 `lookup/my_count.cpp`，目标名 `s05_my_count`。程序里写死一组词 `{"cat", "dog", "cat", "bird", "cat"}`，统计每个词出现的次数，按词的字典顺序打印。应该看到三行：`bird 1`、`cat 3`、`dog 1`。想一想：这里应该用 `map` 还是 `unordered_map`，为什么？遍历时用结构化绑定。

**练习 2：找出第一个重复的编号。** 新建 `lookup/my_repeat.cpp`，目标名 `s05_my_repeat`。给定 `{7, 3, 9, 3, 7}`，从左往右找出第一个「之前已经出现过」的编号并打印。应该看到 `3`。提示：用 `unordered_set`，利用 `insert` 返回值里的 `second`。

**练习 3：取出距离最小的三条记录。** 新建 `algorithm/my_top3.cpp`，目标名 `s05_my_top3`。定义 `struct Hit { int id; float distance; };`，准备六条记录 `{1, 0.9f}`、`{2, 0.2f}`、`{3, 0.5f}`、`{4, 0.2f}`、`{5, 0.7f}`、`{6, 0.1f}`。用 `std::partial_sort` 取出距离最小的三条，距离相同时行号小的在前，然后打印它们的行号。应该看到 `6 2 4`。

**练习 4：把 lambda 改写成结构体。** 新建 `algorithm/my_functor.cpp`，目标名 `s05_my_functor`。先用 lambda 写：`int low = 3; int high = 8;`，用 `std::count_if` 数出 `{1, 4, 8, 9, 5}` 里大于或等于 `low` 并且小于 `high` 的数有几个。再手写一个等价的结构体 `InRange`，它有两个成员和一个 `operator()`，用它再数一遍。两次的结果在同一行打印，应该看到 `2 2`。

**练习 5：把向量存进文件再读回来。** 新建 `files/my_vectors.cpp`，目标名 `s05_my_vectors`。文件的格式是：开头 4 个字节是一个 `std::uint32_t`，表示后面有几个 `float`；后面紧跟这些 `float`。把 `{0.5f, 1.5f, 2.5f, 3.5f}` 按这个格式写进临时目录里的一个文件，然后重新打开文件，先读出个数，再按个数准备好空间读出全部数据，最后打印个数、文件的字节数和最后一个数。应该看到 `4 20 3.5`。做完以后记得删除临时文件。

## 自测题

**问题 1。** `std::vector<int> a(2, 5);` 和 `std::vector<int> b{2, 5};` 里各有哪些元素？

<details>
<summary>查看答案</summary>

`a` 里是两个 5，`b` 里是 2 和 5。圆括号调用的是「个数、初始值」的构造函数，大括号把里面的数当作元素列表。

</details>

**问题 2。** 下面的代码有什么问题？`std::vector<int> ids{1, 2, 3}; int& first = ids[0]; ids.push_back(4); std::cout << first;`

<details>
<summary>查看答案</summary>

`push_back` 可能触发扩容。扩容时所有元素搬到新的内存，旧内存被释放，`first` 这个引用就指向了已经释放的内存，再读它是错误的。正确的做法是在 `push_back` 之后重新取 `ids[0]`，或者事先 `reserve` 足够的容量。

</details>

**问题 3。** `std::unordered_map<std::string, int> m;` 之后执行 `if (m["x"] == 0) { ... }`，表里现在有几项？只想判断 `"x"` 在不在表里，应该怎么写？

<details>
<summary>查看答案</summary>

表里有一项。用方括号访问不存在的键会新建这一项，值是 0。只想判断有没有时写 `m.contains("x")`，既要判断又要用值时写 `auto pos = m.find("x");` 再和 `m.end()` 比较。

</details>

**问题 4。** 把 `int limit = 5; auto f = [limit](int n) { return n >= limit; };` 改写成一个等价的结构体。再说明如果方括号里是 `[&limit]`，结构体的成员应该怎样变。

<details>
<summary>查看答案</summary>

```cpp
struct F {
    int limit;
    bool operator()(int n) const { return n >= limit; }
};
F f{limit};
```

按引用捕获时，成员变成引用 `int& limit;`，它指代外面的那个变量，外面的值变了它也跟着变，并且外面的变量必须活得比这个对象久。

</details>

**问题 5。** 要从一百万个距离里取出最小的 10 个并按从小到大的顺序返回，`sort`、`partial_sort`、`nth_element` 应该选哪一个，为什么？如果这些距离是在搜索过程中一个一个算出来的，又该用什么？

<details>
<summary>查看答案</summary>

选 `partial_sort`。`sort` 会把用不到的九十九万多个也排好，做了多余的工作；`nth_element` 只能把最小的 10 个挪到前面，但它们内部是乱的，不满足「按顺序返回」。距离陆续到来时用堆：维护一个容量为 10、最大值在顶上的堆，每来一个新距离就和堆顶比较，更小就替换堆顶。

</details>

下一章请打开[模板、现代类型与错误处理](../06-generic/README.md)。
