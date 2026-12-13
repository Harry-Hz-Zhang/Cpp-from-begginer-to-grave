# 第 5 章第 4 篇　筛选、排序与取前几名

标准库的 `<algorithm>` 头文件里有一批现成的函数，叫**算法**，例如计数、排序、查找。它们不关心数据放在哪种容器里，只接收一对迭代器表示「从哪里到哪里」。很多算法还需要你告诉它「按什么规则」，这个规则要用一段可以调用的代码来表达。所以这一篇先讲清楚 lambda，再讲排序，最后讲向量检索的核心操作：从一大批候选里取出最好的几个。

## 筛选函数前面的方括号是什么？

这里有三个分数 4、5、9。程序先把及格线设成 5，写好判断规则以后又把及格线改成了 8。最后算出来有几个人及格？打开 [predicate.cpp](algorithm/predicate.cpp)，先猜再运行 `s05_predicate`。

```cpp
std::vector<int> scores{4, 5, 9};
int limit = 5;
auto keep = [limit](int n) { return n >= limit; };
limit = 8;
std::cout << std::count_if(scores.begin(), scores.end(), keep) << '\n';
```

预期输出是 `2`。

`[limit](int n) { return n >= limit; }` 是一段直接写在使用位置的小函数，叫 **lambda**，也有人叫它匿名函数。它分成三部分。

| 部分 | 写的是什么？ | 这个例子里 |
| --- | --- | --- |
| 方括号 `[limit]` | **捕获列表**：这段函数要用到外面的哪些变量。 | 把外面的 `limit` 复制一份带进来。 |
| 圆括号 `(int n)` | 形参，和普通函数一样。 | 每次调用时收到一个分数。 |
| 花括号 `{ ... }` | 函数体。 | 判断分数是否达到及格线。 |

`std::count_if` 从 `scores.begin()` 走到 `scores.end()`，把每个元素交给 `keep` 判断一次，数出有几个让它返回真。像 `keep` 这样接收一个元素、回答是或否的函数叫**谓词**。

为什么是 2 而不是 1？因为 `[limit]` 在 lambda **创建的那一刻**把 5 复制了进去。之后外面的 `limit` 改成 8，lambda 里的那一份仍然是 5，所以 5 和 9 都及格。

**改一处，先猜结果，再运行。** 把 `[limit]` 改成 `[&limit]`。多出来的 `&` 表示不复制，而是让 lambda 直接使用外面那个变量。这时规则读到的是 `limit` 现在的值 8，只有 9 及格，输出变成 `1`。

### lambda 到底是什么？

光靠「复制一份」和「直接使用」这两句话去记两种捕获，很容易记混。更好的办法是弄明白 lambda 在编译器眼里是什么。答案是：**lambda 就是编译器替你写的一个带 `operator()` 的小类，方括号里捕获的变量就是这个类的成员变量。**

打开 [functor_vs_lambda.cpp](algorithm/functor_vs_lambda.cpp)。它把同一个规则写了两遍，一遍是手写的类，一遍是 lambda。运行 `s05_functor_vs_lambda`。

```cpp
struct AtLeast {                 // 手写版本。
    int limit;                   // 成员变量记住及格线。
    bool operator()(int n) const { return n >= limit; }
};

int limit = 5;
AtLeast by_hand{limit};                                   // 把 5 复制进对象的成员。
auto by_lambda = [limit](int n) { return n >= limit; };   // 编译器替你生成一个同样的类。
limit = 8;
std::cout << std::count_if(scores.begin(), scores.end(), by_hand) << ' '
          << std::count_if(scores.begin(), scores.end(), by_lambda) << ' '
          << sizeof(by_hand) << sizeof(by_lambda) << '\n';
```

预期输出是 `2 2 44`。

`AtLeast` 是一个普通的结构体，只是多了一个名字很特别的成员函数 `operator()`。有了它，这个结构体的对象后面就可以加圆括号调用，写 `by_hand(9)` 就是在调用 `by_hand.operator()(9)`。这种能像函数一样调用的对象叫**函数对象**，上一篇的 `RowIdHash` 也是函数对象。

把两种写法逐项对上。

| 手写的类 | lambda 里对应的部分 |
| --- | --- |
| `struct AtLeast` | 编译器自动起一个你看不到的类名。 |
| 成员变量 `int limit;` | 方括号里的 `limit`。 |
| `AtLeast by_hand{limit};` 把 5 复制进成员 | lambda 创建时，把 5 复制进它的成员。 |
| `bool operator()(int n) const` | 圆括号里的形参和花括号里的函数体。 |

输出证实了这一点。两个计数都是 2，说明它们记住的都是创建时的 5。最后的 `44` 是两个对象各自的大小：都是 4 个字节，正好是一个 `int`。lambda 对象里除了捕获的那个 `limit`，什么都没有。

明白了这层关系，两种捕获方式就不用背了。

- `[limit]` 是**按值捕获**：类里有一个 `int` 成员，创建时复制外面的值。之后外面怎么变都与它无关。
- `[&limit]` 是**按引用捕获**：类里有一个引用成员 `int&`，它指代外面那个变量。外面变了，它看到的也变。

按引用捕获还带来一个必须小心的后果：引用成员不负责让外面的变量活着。如果 lambda 活得比那个变量久，例如被存起来、过一会儿再调用，而变量所在的函数已经返回，那么 lambda 里的引用就悬空了，这和第 3 章讲的悬空引用是同一个错误。

**改一处，先猜结果，再运行。** 把 `[limit]` 改成 `[&limit]`。输出变成 `2 1 48`。手写的对象仍然按 5 算，lambda 改按 8 算。lambda 的大小变成了 8，因为它的成员从一个 `int` 变成了一个引用，引用在内存里占一个地址的大小。

方括号里还有几种写法，读代码时会遇到。

| 捕获列表 | 意思 |
| --- | --- |
| `[]` | 不使用外面的任何局部变量。 |
| `[limit]` | 按值捕获 `limit`。 |
| `[&limit]` | 按引用捕获 `limit`。 |
| `[=]` | 函数体里用到的外部变量，全部按值捕获。 |
| `[&]` | 函数体里用到的外部变量，全部按引用捕获。 |
| `[after, &visit]` | 混合：`after` 按值，`visit` 按引用。 |
| `[this]` | 捕获当前对象的指针，见下一小节。 |
| `[limit = base + 1]` | 初始化捕获，见再下一小节。 |

> 📝 **工程经验**：真实工程对两种捕获有一条简单的取舍标准：lambda 当场用完就丢，可以按引用捕获；lambda 要存起来或者交给别的线程以后再执行，就必须按值捕获。原因就是上面说的悬空引用，它不会在编译时报错，只会在运行时偶尔出错。Hector 清理过期日志段的那句 `std::erase_if(segments_, [snapshot_lsn](const Segment &segment) { ... })`（`src/storage/file_wal_impl.cpp`）按值捕获了一个整数；这个函数返回之前 lambda 就用完了，按值捕获只是因为复制一个整数没有成本。Infinity 在 `src/storage/knn_index/knn_ivf/ivf_index_storage.cpp` 里调用 `std::nth_element` 时，比较器写成 `[&ip_result](const u32 a, const u32 b) { return ip_result[a] > ip_result[b]; }`，它按引用捕获了一整个数组，因为复制数组很贵，而比较器在这一句调用结束时就不再使用。拿不准时按值捕获更安全。

### 写在成员函数里的 lambda，怎样用到对象自己的成员？

打开 [capture_this.cpp](algorithm/capture_this.cpp)，运行 `s05_capture_this`。

```cpp
class Filter {
public:
    explicit Filter(int limit) : limit_(limit) {}

    int count(const std::vector<int>& scores) const {
        auto passed = [this](int n) { return n >= limit_; };
        return static_cast<int>(std::count_if(scores.begin(), scores.end(), passed));
    }

private:
    int limit_;
};
```

`main` 里创建 `Filter filter{5};`，再调用 `filter.count({4, 5, 9})`。预期输出是 `2`。

`limit_` 不是 `count` 函数里的局部变量，而是对象的成员，所以不能写 `[limit_]` 去捕获它。成员函数里访问成员，靠的是第 4 章讲过的 `this` 指针，`limit_` 其实是 `this->limit_` 的简写。因此要捕获的是 `this`。`[this]` 把指向当前对象的指针复制进 lambda，函数体里就能照常写 `limit_`。

**改一处，先读报错。** 把 `[this]` 改成 `[]`。本机的报错是 `'this' cannot be implicitly captured in this context`，意思是函数体用到了 `this`，方括号里却没有声明要捕获它。

`[this]` 捕获的是指针，不是对象的副本。所以它和按引用捕获有同样的风险：如果 lambda 活得比对象久，里面的 `this` 就指向了一个已经销毁的对象。

> 📝 **工程经验**：`[this]` 最常见的用途是把一个成员函数包装成回调，交给别的模块去调用。Hector 的 `Engine::Recover`（`src/core/engine_impl.cpp`）里是 `wal_->LoadSnapshot([this](ByteReader &in) { return LoadCatalog(in); })`。日志模块读出快照数据以后，调用这个 lambda，lambda 再通过 `this` 调用引擎自己的 `LoadCatalog`。这样日志模块完全不需要知道引擎的存在，它只认识一个「接收 `ByteReader`、返回状态」的可调用对象。Infinity 的阻塞队列（`src/common/blocking_queue.cppm`）里的 `full_cv_.wait(lock, [this] { return queue_.size() < capacity_; });` 也是同样的用法，等待条件里要读队列自己的成员。

### 方括号里写等号是在做什么？

打开 [capture_init.cpp](algorithm/capture_init.cpp)，运行 `s05_capture_init`。

```cpp
int base = 10;
auto above = [limit = base + 1](int n) { return n > limit; };
std::cout << above(11) << above(12) << ' ';

auto page = std::make_unique<int>(7);
auto reader = [owned = std::move(page)] { return *owned; };
std::cout << reader() << ' ' << (page == nullptr) << '\n';
```

预期输出是 `01 7 1`。

`[limit = base + 1]` 叫**初始化捕获**。等号左边是给 lambda 新建的成员起的名字，右边是它的初值。套用「lambda 是一个类」的说法，这相当于给那个类加了一个成员 `limit`，并且用 `base + 1` 初始化它。外面并没有一个叫 `limit` 的变量。`above(11)` 问 11 是否大于 11，得到 0；`above(12)` 得到 1。

第二个例子展示了初始化捕获真正不可替代的用途。`page` 是独占指针，[第 3 章第 3 篇](../03-memory/3-owner.md)讲过它不能复制，只能用 `std::move` 转交。普通的按值捕获 `[page]` 需要复制，行不通。`[owned = std::move(page)]` 把所有权移进了 lambda 的成员 `owned`，lambda 成了这块内存的新主人。最后的 1 说明外面的 `page` 已经变空。`reader` 没有形参，所以圆括号可以省略。

**改一处，先读报错。** 把 `[owned = std::move(page)]` 改成 `[owned = page]`。本机的报错是 `call to implicitly-deleted copy constructor of 'unique_ptr<int>'`，意思是独占指针的拷贝构造函数被删除了，不允许复制。

> 📝 **工程经验**：初始化捕获经常用来解决上一小节提到的「`this` 可能已经失效」的问题。Infinity 的 `MemoryIndexer::Commit`（`src/storage/invertedindex/memory_indexer_impl.cpp`）把任务交给线程池时写的是 `[offline, weak_ptr = weak_from_this()](int id) { ... }`。它没有捕获 `this`，而是捕获了一个指向自己的弱指针。任务真正开始执行时，第一句是 `if (const auto shared_ptr = weak_ptr.lock(); shared_ptr)`，先确认对象还活着，再去使用它。弱指针在第 3 章第 3 篇讲过，带分号的 `if` 在第 2 章第 2 篇讲过。

## 距离相同时，谁排在前面？

打开 [order.cpp](algorithm/order.cpp)，运行 `s05_order`。

```cpp
struct Hit {
    int id;
    int distance;
};

std::vector<Hit> hits{{7, 1}, {1, 4}, {2, 1}};
std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {
    if (a.distance == b.distance) return a.id < b.id;
    return a.distance < b.distance;
});
for (const Hit& hit : hits) std::cout << hit.id << ' ';
```

预期输出是 `2 7 1`，列出的是排序以后的行号。

`std::sort` 把一个范围里的元素排好序。整数可以直接比大小，`Hit` 这样的结构体不行，所以要通过第三个实参告诉它排序规则。这个实参叫**比较器**，它接收两个元素，回答一个问题：**左边这个应该排在右边那个的前面吗？**

这里的规则是先比距离，距离小的在前。行号 7 和行号 2 的距离都是 1，分不出先后，于是再比行号，2 排在 7 前面。行号 1 的距离是 4，排在最后。

比较器有一条硬性规定：**拿同一个元素和它自己比，必须返回假。**一个元素不应该排在自己前面。所以这里用 `<`，不能用 `<=`。如果写成 `<=`，两个相等的元素会互相声称「我在你前面」，排序算法的内部逻辑被打乱，可能读到数组之外的内存。这属于未定义行为，也就是语言不再保证会发生什么。本机把 `a.id < b.id` 改成 `<=` 以后碰巧仍然打印 `2 7 1`，但是这个结果不可靠，请不要拿它做实验的依据。

为什么需要第二条规则「距离相同比行号」？因为 `std::sort` 不保证相等元素保持原来的先后顺序。不写这条规则，行号 7 和行号 2 谁在前面是不确定的，同一个查询跑两次可能得到不同的结果。

> 📝 **工程经验**：数据库的排序规则一定要把所有「并列」的情况都分出先后，否则同一条查询的结果顺序会飘忽不定，分页查询会出现同一行在两页里重复、或者某一行哪一页都没有。Hector 的 `Fuse` 函数（`src/core/fusion_impl.cpp`）里的比较器写的是：分数不同时 `return a.score > b.score;`，分数相同时 `return a.row_id < b.row_id;`，旁边的注释写着「分数降序，同分按 row id 升序」。行号是唯一的，所以用它收尾以后，任意两条记录都能分出先后。

## 只要最好的几个，有必要全部排序吗？

向量检索最常见的需求是「从一万个候选里找出最近的 10 个」。把一万个全部排好序当然能得到答案，但是后面九千九百九十个的顺序根本没人关心，那部分工作是白做的。标准库有三种更省事的办法。

### 只排好前 k 个

打开 [partial.cpp](algorithm/partial.cpp)，运行 `s05_partial`。

```cpp
std::vector<int> distances{9, 4, 7, 1, 8};
std::partial_sort(distances.begin(), distances.begin() + 2, distances.end());
std::cout << distances[0] << ' ' << distances[1] << '\n';
distances.resize(2);   // 丢掉后面用不到的部分。
std::cout << distances.size() << '\n';
```

预期输出是两行，`1 4` 和 `2`。

`std::partial_sort` 接收三个迭代器：起点、中间点、终点。它保证从起点到中间点的这一段放着整个范围里最小的几个数，并且已经排好序。中间点之后的元素是什么顺序，它不作任何保证。

```text
调用之前：  9  4  7  1  8
调用之后：  1  4 | ?  ?  ?      竖线左边是最小的两个并且有序，右边的顺序不确定
```

`distances.begin() + 2` 是「起点往后数两个位置」。`vector` 的迭代器可以像这样加一个整数。拿到前两名以后，`resize(2)` 把后面用不到的元素丢掉。

**改一处，先猜结果，再运行。** 把 `begin() + 2` 改成 `begin() + 3`，再把打印语句改成同时打印 `distances[2]`。第一行输出变成 `1 4 7`。

### 只找出第 k 个

有时连前 k 个的内部顺序都不需要，只想把最好的 k 个和其余的分开。打开 [nth.cpp](algorithm/nth.cpp)，运行 `s05_nth`。

```cpp
std::vector<int> distances{9, 4, 7, 1, 8};
auto third = distances.begin() + 2;
std::nth_element(distances.begin(), third, distances.end());
std::cout << *third << ' ';
std::cout << (*std::max_element(distances.begin(), third) <= *third) << '\n';
```

预期输出是 `7 1`。

`std::nth_element` 只保证一件事：中间那个迭代器指向的位置上，放着完整排序以后本该在这里的元素。五个数排好序是 1、4、7、8、9，下标 2 的位置应该是 7。同时它保证这个位置前面的元素都不比它大，后面的都不比它小，但是两边各自的内部不排序。

```text
调用之后：  ?  ?  7  ?  ?
           └小于等于 7┘   └大于等于 7┘
```

第二个输出验证了这一点：`std::max_element` 找出前两个数里最大的那个，它确实不超过 7。

三种办法的工作量依次减少，保证的东西也依次减少。

| 算法 | 保证什么？ | 工作量 | 什么时候用？ |
| --- | --- | --- | --- |
| `std::sort` | 全部有序。 | 最大。 | 需要全部结果都有序。 |
| `std::partial_sort` | 前 k 个是最小的，并且有序。 | 中等。 | 要把前 k 名按顺序返回给用户。 |
| `std::nth_element` | 第 k 个就位，它前面的都不比它大。 | 最小。 | 只要挑出 k 个，不关心它们的先后。 |

> 📝 **工程经验**：两个真实工程各用了其中一种，原因正好对应表里的最后一列。Hector 要把结果按顺序返回给用户，所以 `Fuse` 的最后三句是 `std::partial_sort(fused.begin(), fused.begin() + static_cast<std::ptrdiff_t>(keep), fused.end(), better);`、`fused.resize(keep);`、`return fused;`，和本节的示例是同一个模式。Infinity 的倒排文件索引在查询时要从所有聚类中心里挑出最近的几个去细查，挑出来就行，不需要排序，所以用的是 `std::nth_element`（`src/storage/knn_index/knn_ivf/ivf_index_storage.cpp`）。

## 排序以后，去重为什么还要再删一次？

假设调用者想读取第 4、2、4、2 列，每一列只需要读一次。打开 [distinct.cpp](algorithm/distinct.cpp)，运行 `s05_distinct`。

```cpp
std::vector<int> columns{4, 2, 4, 2};
std::sort(columns.begin(), columns.end());   // 相同的列号先排到一起。
auto stop = std::unique(columns.begin(), columns.end());
std::cout << "size=" << columns.size() << " kept=" << stop - columns.begin() << '\n';
columns.erase(stop, columns.end());
std::cout << "size=" << columns.size() << '\n';
for (int column : columns) std::cout << column << '\n';
```

预期输出是四行：`size=4 kept=2`、`size=2`、`2`、`4`。

第一行很奇怪：明明只留下了两个数，数组的大小为什么还是 4？原因是标准库的算法只通过迭代器挪动元素，它们**无权改变容器的大小**。

| 这句执行完以后 | 数组里是什么？ | 数组长度 |
| --- | --- | --- |
| `std::sort` | 2、2、4、4。 | 4 |
| `std::unique` | 把连续相等的数压到只剩一份，挪到前面，开头两个是 2、4。返回的 `stop` 指向保留部分之后的位置，`stop` 后面的内容不再有意义。 | 仍然是 4 |
| `columns.erase(stop, columns.end())` | 容器自己删掉从 `stop` 到结尾的那一段，只剩 2、4。 | 变成 2 |

`std::unique` 只处理**相邻**的重复元素，所以必须先排序把相同的数挪到一起。两个 `vector` 的迭代器相减，得到它们相隔几个元素，`stop - columns.begin()` 因此是 2。

**改一处，先猜结果，再运行。** 删掉排序那一句。4、2、4、2 里没有两个相邻的数相同，`unique` 什么都没去掉，第一行变成 `size=4 kept=4`。

Hector 的 `src/core/table_impl.cpp` 里有 `columns.erase(std::unique(...), columns.end())` 这样把两步写成一句的用法，读的时候把内层调用的返回值想成这里的 `stop` 就可以了。

## 在排好序的数据里找位置

打开 [lower.cpp](algorithm/lower.cpp)，运行 `s05_lower`。

```cpp
std::vector<int> ids{2, 4, 6, 8};   // 记录按行号从小到大排列。
for (int target : {4, 5, 9}) {
    auto pos = std::lower_bound(ids.begin(), ids.end(), target);
    std::cout << "from=" << target << ' ';
    if (pos == ids.end()) {
        std::cout << "end\n";
    } else {
        std::cout << "next=" << *pos << '\n';
    }
}
```

预期输出是三行。

| 要找的行号 | 程序打印什么？ | 为什么？ |
| --- | --- | --- |
| 4 | `from=4 next=4` | 4 本身就在里面。 |
| 5 | `from=5 next=6` | 没有 5，第一个不小于 5 的是 6。 |
| 9 | `from=9 end` | 最大的只有 8，返回尾后位置。 |

`std::lower_bound` 在一个**已经排好序**的范围里，找出第一个**大于或等于**目标的元素。它每次查看中间的元素，一下排除掉不可能的那一半，所以即使有一百万个元素，也只需要查看大约 20 次。这种找法叫**二分查找**。前提是数据必须有序，对乱序的数据调用它，结果没有意义。

它返回的是「第一个不小于目标」的位置，不代表找到了目标本身。想判断「恰好有第 5 行」，还要在位置有效的前提下再检查 `*pos == 5`。

元素是结构体时，要告诉它拿哪个成员来比。打开 [lower_struct.cpp](algorithm/lower_struct.cpp)，运行 `s05_lower_struct`。

```cpp
struct Posting {
    int id;
    float weight;
};

std::vector<Posting> postings{{2, 0.5f}, {4, 1.5f}, {8, 0.25f}};
auto pos = std::lower_bound(postings.begin(), postings.end(), 4,
                            [](const Posting& p, int id) { return p.id < id; });
std::cout << pos->id << ' ' << pos->weight << ' ' << (pos - postings.begin()) << '\n';
```

预期输出是 `4 1.5 1`。

第四个实参是比较函数。它的两个形参类型不同：左边是容器里的元素，右边是要找的目标。函数体只拿元素的 `id` 和目标比较。`pos` 指向一个结构体，所以用箭头访问成员，`pos->id` 是 4，`pos->weight` 是 1.5。最后一项用迭代器相减算出它的下标是 1。

**改一处，先猜结果，再运行。** 把要找的 4 改成 5。没有 `id` 为 5 的项，返回的是第一个 `id` 不小于 5 的项，输出变成 `8 0.25 2`。

> 📝 **工程经验**：倒排索引的每个词对应一长串「行号加权重」，并且按行号排好序。查询时要反复问「这个词的列表里，从某个行号开始的下一项在哪里」，这正是 `lower_bound` 的用途。Hector 的 `src/index/inverted_impl.cpp` 里是 `std::lower_bound(items.begin(), items.end(), row_id, [](const Posting &p, RowId id) { return p.id < id; });`，和上面的示例几乎一字不差。保持列表有序是有代价的，插入时要找对位置；但是换来的是查询时每次定位只要十几二十步。

## 数据一条一条地来，怎样始终留住最好的几个？

`partial_sort` 和 `nth_element` 都要求所有候选已经放在一个数组里。可是图索引搜索时，候选是一边走一边发现的，不可能等全部找完再挑。这时需要一种结构：能随时放进新元素，并且随时能立刻知道「当前最大的是谁」。这种结构叫**堆**。

这里的「堆」是一种组织数据的方式，和第 3 章讲的「在堆上申请内存」是两件毫无关系的事，只是中文和英文都碰巧用了同一个词。

### 为什么先看到最大的距离？

打开 [heap.cpp](algorithm/heap.cpp)，运行 `s05_heap`。

```cpp
std::priority_queue<int> distances;
for (int d : {4, 9, 1}) distances.push(d);
std::cout << distances.top() << ' ';
distances.pop();
std::cout << distances.top() << '\n';
```

预期输出是 `9 4`。

`std::priority_queue` 是**优先队列**，内部用堆来组织元素。它只提供三个主要操作：`push` 放进一个元素，`top` 查看当前最优先的元素，`pop` 移走它。默认情况下，最大的数最优先。所以第一次 `top()` 看到 9，移走以后再看是 4。

为什么「只留最近的两个点」反而要用一个把**最大**距离放在顶上的结构？因为每来一个新候选，要回答的问题是「它比我手里最差的那个好吗」。最差的就是距离最大的，把它放在顶上，一眼就能看到，要淘汰时也直接移走它。

堆顶只说明谁最优先。堆内部的其他元素并没有排好序，所以优先队列不提供遍历。

**改一处，先猜结果，再运行。** 把 `{4, 9, 1}` 改成 `{4, 9, 1, 12}`。输出变成 `12 9`。

### 让最小的排在堆顶

有时候需要反过来，让最小的最优先，例如「下一步先去探索最近的那个候选」。打开 [min_queue.cpp](algorithm/min_queue.cpp)，运行 `s05_min_queue`。

```cpp
std::priority_queue<int, std::vector<int>, std::greater<int>> nearest;
for (int d : {4, 9, 1}) nearest.push(d);
std::cout << nearest.top() << ' ';

auto farther = [](const Hit& a, const Hit& b) { return a.distance > b.distance; };
std::priority_queue<Hit, std::vector<Hit>, decltype(farther)> candidates;
candidates.push({7, 4});
candidates.push({2, 1});
std::cout << candidates.top().id << '\n';
```

预期输出是 `1 2`。`Hit` 是一个有 `id` 和 `distance` 两个成员的结构体。

`std::priority_queue` 一共有三个模板实参。平时只写第一个，后两个用默认值。

| 第几个 | 是什么？ | 默认值 |
| --- | --- | --- |
| 第一个 | 元素的类型。 | 必须写。 |
| 第二个 | 内部用哪种容器保存元素。 | `std::vector<元素类型>` |
| 第三个 | 比较器的类型。 | `std::less<元素类型>`，结果是最大的在顶上。 |

想换比较器，就得把前两个也写出来，因为模板实参只能从右边开始省略。`std::greater<int>` 是标准库提供的一个函数对象类型，它的 `operator()` 做的是 `a > b`。把它换上去，最小的数就到了顶上。

规则有点反直觉：比较器回答的是「`a` 的优先级比 `b` 低吗」。用「大于」作比较器，就是说「数值大的优先级低」，于是数值小的浮到顶上。

元素是结构体时没有现成的比较器，可以用 lambda。但是模板实参要的是一个**类型**，而 lambda 是一个对象，它的类型名是编译器起的，你写不出来。`decltype(farther)` 的意思是「取 `farther` 这个变量的类型」，正好解决这个问题。`decltype` 在第 6 章还会再讲。

**改一处，先猜结果，再运行。** 把第一个队列的声明改成 `std::priority_queue<int> nearest;`。它恢复成默认的大顶堆，输出变成 `9 2`。

> 📝 **工程经验**：图索引的搜索同时需要两个方向相反的堆：一个把最近的候选放在顶上，决定下一步去探索谁；另一个把最远的结果放在顶上，决定淘汰谁。Hector 的 `HnswIndex::SearchLayer`（`src/index/hnsw/hnsw_impl.cpp`）里连着两句是 `auto farther = [](const Hit &a, const Hit &b) { return HitLess(b, a); };` 和 `std::priority_queue<Hit, std::vector<Hit>, decltype(farther)> candidates;`，这就是本节的写法。它把现成的比较函数 `HitLess` 的两个实参对调，得到方向相反的比较器，而不是另写一套比较逻辑，这样两个堆的排序规则永远保持一致。

### 直接在 vector 上维护一个堆

`std::priority_queue` 有两个限制：不能一次把所有元素拿出来，也不能替换堆顶。标准库把堆的底层操作也公开成了算法，可以直接作用在 `vector` 上。打开 [heap_on_vector.cpp](algorithm/heap_on_vector.cpp)，运行 `s05_heap_on_vector`。它从 4、9、1、3 里留下最小的两个。

```cpp
std::vector<int> heap;   // 堆顶 heap.front() 是当前留下的数里最大（最差）的一个。
const std::size_t keep = 2;
for (int d : {4, 9, 1, 3}) {
    if (heap.size() < keep) {
        heap.push_back(d);
        std::push_heap(heap.begin(), heap.end());   // 把刚放到末尾的数调整到合适的位置。
    } else if (d < heap.front()) {
        std::pop_heap(heap.begin(), heap.end());    // 把堆顶换到末尾。
        heap.back() = d;                            // 用新来的数顶替它。
        std::push_heap(heap.begin(), heap.end());
    }
}
std::sort_heap(heap.begin(), heap.end());           // 把堆整理成从小到大。
std::cout << heap[0] << ' ' << heap[1] << '\n';
```

预期输出是 `1 3`。

三个算法各做一件事。`std::push_heap` 假定除了最后一个元素以外已经是一个堆，它把最后一个元素调整到合适的位置。`std::pop_heap` 把堆顶挪到末尾，剩下的部分重新调整成堆，它并不删除元素。`std::sort_heap` 把一个堆变成从小到大排好序的数组。

| 来了哪个距离？ | 走哪个分支？ | 处理完以后堆里有什么？ | 堆顶 |
| --- | --- | --- | --- |
| 4 | 还没装满，直接放进去。 | 4 | 4 |
| 9 | 还没装满，直接放进去。 | 9、4 | 9 |
| 1 | 已经装满。1 比堆顶 9 小，用 1 换掉 9。 | 4、1 | 4 |
| 3 | 已经装满。3 比堆顶 4 小，用 3 换掉 4。 | 3、1 | 3 |

循环结束时堆里是 3 和 1，`sort_heap` 把它们整理成 1、3。整个过程里数组最多只有两个元素，无论来多少个候选，占用的内存都不变。

**改一处，先猜结果，再运行。** 在输入的末尾加一个 2，变成 `{4, 9, 1, 3, 2}`。2 比堆顶 3 小，换掉 3，输出变成 `1 2`。

> 📝 **工程经验**：这二十行就是 Hector 里 `TopK` 类的全部思路。它的 `Push`（`src/index/top_k.cppm`）和上面的循环体是同一个结构：没装满就 `heap_.push_back(hit);` 加 `std::push_heap`，装满以后如果新来的更好，就 `std::pop_heap`、`heap_.back() = hit;`、`std::push_heap` 三连。取结果的 `Take` 先 `std::sort_heap`，再 `return std::move(heap_);` 把整个数组交出去。不用 `std::priority_queue` 的原因就在最后这一步：优先队列不允许把内部的数组整个拿走，只能一个一个 `pop`。

## 选读：用一个整数记住多行是否可见

这一小节用到[第 2 章第 5 篇](../02-syntax/5-bits.md)的位运算，没读过那一篇可以跳过。打开 [mask.cpp](algorithm/mask.cpp)，运行 `s05_mask`。

```cpp
std::uint32_t mask = 0;
mask |= 1u << 1;  // 把 1 左移一位，用按位或把这一位点亮。
mask |= 1u << 3;
bool visible = (mask & (1u << 3)) != 0;  // 按位与只留下第 3 位。
std::cout << mask << ' ' << visible << '\n';
```

预期输出是 `10 1`。给每一行分配一个二进制位，1 表示可见，0 表示不可见。第 1 行和第 3 行可见，低四位是 `1010`，也就是十进制的 10。最后检查第 3 行，这一位是 1。

**改一处，先猜结果，再运行。** 只把 `bool visible` 那一行里的 `1u << 3` 改成 `1u << 2`。第 2 行不可见，输出变成 `10 0`。

下一篇请读[文件、目录与计时](5-files.md)。
