# 第 5 章第 3 篇　按键查找

`std::vector` 按位置存取元素。很多时候我们手里没有位置，只有一个名字或者一个编号，想问「它对应的数据是什么」。这一篇讲按键查找的容器，最后解决一个真实工程里天天遇到的问题：怎样用自己的结构体当键。

## 查一个不存在的列名，表会多出一列吗？

打开 [dictionary.cpp](lookup/dictionary.cpp)，运行 `s05_dictionary`。

```cpp
std::unordered_map<std::string, int> columns{{"price", 1}};
auto pos = columns.find("title");
std::cout << (pos == columns.end()) << ' ';
std::cout << columns["title"] << ' ' << columns.size() << '\n';
```

预期输出是 `1 0 2`。

`std::unordered_map<std::string, int>` 保存一批「键和值」的配对，尖括号里先写键的类型，再写值的类型。这里列名 `price` 是**键**，列号 1 是**值**。它的中文名是**哈希表**，名字的由来在本篇最后一节解释，现在只要知道它按键查找非常快。

`columns.find("title")` 按键查找，返回一个迭代器。找到了，迭代器指向那一项；没找到，返回尾后位置 `end()`。第一个输出 1 表示 `pos == columns.end()` 成立，也就是没找到 `title`。

接下来的 `columns["title"]` 是初学者最容易踩的坑。**用方括号访问一个不存在的键，哈希表会当场新建这一项**，值是这个类型的零值，整数就是 0。所以第二个输出是 0，第三个输出显示表里已经有了两项。一次看起来只是「读」的操作，悄悄改变了表的内容。

**改一处，先猜结果，再运行。** 把 `columns["title"]` 改成 `columns.contains("title")`。`contains` 只回答有没有，不会新建。输出变成 `1 0 1`，表里仍然只有一项。

### 找到一项以后，怎样读它的键和值？

打开 [entry.cpp](lookup/entry.cpp)，运行 `s05_entry`。

```cpp
std::unordered_map<std::string, int> columns{{"price", 1}};

auto pos = columns.find("price");
if (pos != columns.end()) {
    std::cout << pos->first << '=' << pos->second << ' ';   // first 是键，second 是值。
}
std::cout << columns.contains("title") << ' ';   // 只回答有没有，不会新建。
std::cout << columns.at("price") << ' ';         // 键不存在时抛出异常，而不是新建。
columns.erase("price");
std::cout << columns.size() << '\n';
```

预期输出是 `price=1 0 1 0`。

哈希表里的每一项是一个 `std::pair`，键在 `first`，值在 `second`。迭代器指向这一对值，所以用箭头访问：`pos->first` 和 `pos->second`。箭头的用法和第 4 章通过指针访问成员一样。使用 `pos` 之前先和 `end()` 比较，这一步不能省。

| 写法 | 键存在时 | 键不存在时 | 什么时候用？ |
| --- | --- | --- | --- |
| `map.find(key)` | 返回指向这一项的迭代器。 | 返回 `end()`。 | 既要判断有没有，又要用到值，只查一次。 |
| `map.contains(key)` | 返回真。 | 返回假。 | 只关心有没有。 |
| `map.at(key)` | 返回值的引用。 | 抛出异常。 | 确信键一定存在。 |
| `map[key]` | 返回值的引用。 | 新建一项，再返回它的引用。 | 就是想「没有就新建」，例如计数。 |

**改一处，先猜结果，再运行。** 把 `columns.at("price")` 改成 `columns.at("title")`。程序打印出 `price=1 0 ` 以后崩溃，本机的报错是 `terminating due to uncaught exception of type std::out_of_range: unordered_map::at: key not found`。异常是什么、怎样接住它，第 6 章讲。

> 📝 **工程经验**：真实代码里查表几乎都写成「`find` 一次，判断，再用迭代器」。原因是先 `contains` 再用方括号取值，同一个键要算两次位置；用 `find` 只算一次，拿到的迭代器既能判断有没有，又能直接取值。第 2 章讲过的「带初始化语句的 `if`」在这里正好用上，写成 `if (auto pos = map.find(key); pos != map.end()) { ... }`，迭代器的寿命就被关在这个 `if` 里。

## 只关心有哪些编号

如果不需要值，只关心某个键出现过没有，就用集合。打开 [deduplicate.cpp](lookup/deduplicate.cpp)，运行 `s05_deduplicate`。

```cpp
std::set<int> ids{9, 2, 9};
ids.insert(5);
for (auto id : ids) {
    std::cout << id << ' ';
}
```

预期输出是 `2 5 9`。`std::set` 做了两件事：重复的 9 只留一份；遍历时按从小到大的顺序给出元素。

**改一处，先猜结果，再运行。** 把循环里的 `auto id` 改成 `const auto& id`，输出不变。前者每轮复制一份编号，后者直接借用集合里的元素。复制一个整数很便宜，元素换成长字符串时，借用可以省掉复制字符的工作。

不需要排序、只想最快地判断「有没有」时，用 `std::unordered_set`。打开 [seen.cpp](lookup/seen.cpp)，运行 `s05_seen`。

```cpp
std::unordered_set<int> seen;
bool first = seen.insert(7).second;    // second 表示这次是否真的放进去了。
bool again = seen.insert(7).second;    // 7 已经在里面，这次不会重复放。
std::cout << first << again << ' ' << seen.contains(7) << seen.contains(8) << ' ';
seen.erase(7);
std::cout << seen.size() << '\n';
```

预期输出是 `10 10 0`。

`insert` 返回一对值，其中 `second` 是一个布尔值，说明这次有没有真的插入。第一次插入 7 成功，得到 1。第二次 7 已经在里面，得到 0。「插入并顺便知道它是不是新的」只需要一次调用，这在图搜索里用来记录「这个节点访问过没有」。

**改一处，先猜结果，再运行。** 把第二次的 `seen.insert(7)` 改成 `seen.insert(8)`。两次都是新元素，输出变成 `11 11 1`。

带 `unordered_` 前缀和不带前缀的容器成对出现，区别如下。

| 比较项 | `std::map`、`std::set` | `std::unordered_map`、`std::unordered_set` |
| --- | --- | --- |
| 遍历的顺序 | 按键从小到大。 | 不确定，不要依赖。 |
| 查找一个键要多久？ | 元素越多越慢，但增长很缓慢。一百万个元素大约比较 20 次。 | 平均只要固定的几步，与元素个数无关。 |
| 对键的类型有什么要求？ | 能用 `<` 比较大小。 | 能算哈希值，并且能用 `==` 比较是否相等。 |
| 什么时候用？ | 需要按顺序遍历，或者要找「大于等于某个键的第一项」。 | 只按键精确查找。 |

## 怎样给一对值分别起名字？

遍历 `map` 时，每一项是一个 `pair`，写 `item.first` 和 `item.second` 读起来不直观。打开 [binding.cpp](lookup/binding.cpp)，运行 `s05_binding`。

```cpp
std::map<int, int> counts{{7, 1}};
for (auto& [id, count] : counts) {
    ++count;  // 直接修改这一项的值，键 id 保持不变。
}
const auto& [id, count] = *counts.begin();
std::cout << id << ' ' << count << '\n';
```

预期输出是 `7 2`。

`auto& [id, count]` 这种写法叫**结构化绑定**。方括号里按顺序给这一项的各个部分起名字：`id` 是键，`count` 是值。`auto` 后面的 `&` 表示这两个名字直接指代容器里的原数据，而不是副本，所以 `++count` 改到的是表里的计数。结构化绑定对 `pair`、`tuple` 和所有成员都是公开的结构体都能用。

**改一处，先猜结果，再运行。** 去掉循环里的 `&`，写成 `for (auto [id, count] : counts)`。输出变成 `7 1`。这一次循环里加一的是副本，表里的计数没有变。

> 📝 **工程经验**：结构化绑定让遍历 `map` 的循环一眼就能看出键和值各是什么，真实工程里凡是遍历键值对的地方都这样写。Hector 保存快照时写的是 `for (auto &[name, db] : databases_)`，紧接着的内层循环是 `for (auto &[key, table] : db.tables)`（`src/core/snapshot_impl.cpp`）。这里用 `auto &` 而不是 `auto`，是因为 `db` 和 `table` 都是很大的对象，复制它们既慢又没有意义。

## 用自己的结构体当哈希表的键

到目前为止，键都是 `int` 或者 `std::string`。数据库里一行的位置常常由两个数共同确定：段号和段内行号。想用这样一个结构体当键，直接写会怎样？

```cpp
struct RowId {
    int segment;
    int offset;
};

std::unordered_map<RowId, float> distances;   // 编译失败
```

本机的报错很长，其中最有用的一句是 `the specified hash does not meet the Hash requirements`，意思是「你指定的哈希方式不满足要求」。要读懂它，先要知道哈希表是怎样工作的。

哈希表内部有一排**桶**。放进一个键时，它先用一个函数把键算成一个整数，这个整数叫**哈希值**，再根据哈希值决定放进哪个桶。查找时重复同样的计算，直接去对应的桶里找，所以很快。

```text
键 {2, 7}  经过哈希函数  得到一个整数  对桶数取余  得到 3 号桶

桶 0: （空）
桶 1: {5, 1} -> 0.5
桶 2: （空）
桶 3: {2, 7} -> 1.5     查找 {2, 7} 时直接来这里，再用 == 确认是不是它
```

图里一共四个桶。不同的键可能算出同一个桶号，所以走到桶里以后，哈希表还要用 `==` 逐个比较，确认找到的确实是想要的键。

由此可见，哈希表对键有两个要求：**能算出哈希值，能用 `==` 比较。** 标准库已经会给整数和字符串算哈希值，却不知道怎样给你的结构体算，所以上面的代码编译失败。打开 [hash_key.cpp](lookup/hash_key.cpp)，看怎样补上这两样东西。运行 `s05_hash_key`。

```cpp
struct RowId {
    int segment;
    int offset;
    bool operator==(const RowId& other) const = default;   // 第一样：相等比较。
};

struct RowIdHash {                                          // 第二样：哈希函数对象。
    std::size_t operator()(const RowId& id) const noexcept {
        std::hash<int> hasher{};                   // 标准库已经会给 int 算哈希值。
        std::size_t high = hasher(id.segment);     // 像调用函数一样使用这个对象。
        std::size_t low = std::hash<int>{}(id.offset);   // 把上面两步写成一行。
        return high ^ (low << 1);                  // 用异或把两个哈希值合成一个。
    }
};

std::unordered_map<RowId, float, RowIdHash> distances;
distances[RowId{2, 7}] = 1.5f;
std::cout << distances.count(RowId{2, 7}) << ' ' << distances.count(RowId{2, 8}) << '\n';
```

预期输出是 `1 0`。`count` 报告这个键有几项，哈希表里只可能是 1 或者 0。

逐个看新出现的写法。

**`bool operator==(...) const = default;`** 让编译器生成「逐个成员比较」的相等运算符，这是[第 4 章第 1 篇](../04-classes/1-data.md)讲过的。

**`struct RowIdHash`** 是一个只有 `operator()` 的结构体。`operator()` 让这个结构体的对象可以像函数一样加圆括号调用，这样的对象叫**函数对象**，下一篇会专门讲它和 lambda 的关系。函数末尾的 `noexcept` 承诺这个函数不会抛出异常，[第 4 章第 2 篇](../04-classes/2-lifetime.md)讲过它。

**`std::hash<int> hasher{};` 和 `hasher(id.segment)`** 分成了两步。`std::hash<int>` 是标准库提供的一个函数对象类型，专门给 `int` 算哈希值。第一步创建一个这种类型的对象，起名 `hasher`。第二步在它后面加圆括号，传入一个整数，得到哈希值。

**`std::hash<int>{}(id.offset)`** 把上面两步写在了一行里。`std::hash<int>{}` 创建一个没有名字的临时对象，紧跟着的 `(id.offset)` 立刻调用它。这种「类型、空花括号、圆括号」连在一起的写法在真实代码里很常见，第一次看到时把它拆回两步读就不难了。

**`high ^ (low << 1)`** 用按位异或把两个哈希值合成一个，[第 2 章第 5 篇](../02-syntax/5-bits.md)讲过异或。把 `low` 先左移一位，是为了让 `{2, 7}` 和 `{7, 2}` 算出不同的结果。

**`std::unordered_map<RowId, float, RowIdHash>`** 的第三个模板实参告诉哈希表用哪个类型来算哈希值。

**改一处，先读报错。** 删掉 `operator==` 那一行再构建。报错是 `invalid operands to binary expression ('const RowId' and 'const RowId')`，意思是编译器不知道怎样比较两个 `RowId`。哈希表走到桶里以后要用 `==` 确认键，缺了它就无法工作。

**再改一处，先猜结果，再运行。** 把哈希函数的最后一句改成 `return 0;`。输出仍然是 `1 0`，程序完全正确。但是所有的键都挤进了同一个桶，每次查找都要把桶里的键逐个比较一遍，哈希表退化成了一个链表。哈希函数写得差不会让结果出错，只会让程序变慢，这种问题很难靠测试发现。

除了传第三个模板实参，还有一种办法是直接告诉标准库「`RowId` 的哈希值这样算」，这要用到第 6 章才讲的模板特化，[第 6 章第 1 篇](../06-generic/1-templates.md)会用这种办法把同一个例子重做一遍。

> 📝 **工程经验**：真实工程里这两样东西总是成对出现，而且紧挨着写，因为它们必须保持一致：两个键相等时，哈希值必须相同，否则哈希表会找不到已经放进去的键。Infinity 的 `src/planner/optimizer/index_scan/filter_expression_push_down.cppm` 里，`MatchCacheKey` 结构体手写了 `bool operator==(const MatchCacheKey &other) const`，紧接着就是 `struct MatchCacheKeyHash`，它的 `operator()` 分别算出四个成员的哈希值，最后一句是 `return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3);`，和本节的合并方式相同。给结构体新增成员时，这两个函数要一起改。

下一篇请读[筛选、排序与取前几名](4-algorithm.md)。
