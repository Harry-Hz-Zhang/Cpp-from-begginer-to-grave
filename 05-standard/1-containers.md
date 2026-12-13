# 第 5 章第 1 篇　把一批数据放进容器

这一篇围绕最常用的容器 `std::vector` 展开，顺带认识固定长度的 `std::array`、两头都能进出的 `std::deque`，以及处理文字的 `std::string` 和 `std::string_view`。

## 圆括号和大括号都会创建数组，结果一样吗？

打开 [initialize.cpp](rows/initialize.cpp)。先猜一猜下面两个数组各有几个数，再运行 `s05_initialize`。

```cpp
std::vector<int> copies(3, 7);
std::vector<int> values{3, 7};
std::cout << copies.size() << ' ' << copies.front() << '\n';
std::cout << values.size() << ' ' << values.front() << '\n';
```

预期输出是两行，第一行 `3 7`，第二行 `2 3`。

第一行用圆括号，调用的是接收「个数、初始值」的构造函数，得到三个 7。第二行用大括号，编译器把里面的整数当作元素列表，得到 3 和 7 两个数。`size()` 报告元素个数，`front()` 读第一个元素。

这是 `std::vector` 这一个类型提供的两种构造方式。别把这个结论套到所有的类上，具体要看那个类提供了哪些构造函数。构造函数是第 4 章的内容。

**改一处，先猜结果，再运行。** 把第二行的 `{3, 7}` 改成 `{3}`。它只装一个数 3，所以第二行输出变成 `1 3`。

## 两条记录，每条三个坐标，哪个数表示行数？

打开 [sequence.cpp](rows/sequence.cpp)，运行 `s05_sequence`。

```cpp
using Row = std::array<float, 3>;     // 每行固定有三个浮点数。
std::vector<Row> rows{{1, 2, 3}};     // 外层的 vector 可以继续添加行。
rows.push_back({4, 5, 6});

std::cout << rows[0].size() << ' ' << rows.size() << ' ' << rows[1][0] << '\n';
```

预期输出是 `3 2 4`。

`std::array<float, 3>` 是长度固定为 3 的数组，长度写在类型里，之后不能改变。`using Row = ...` 给它起了个短名字。外层的 `std::vector<Row>` 把这些数组排成一张表，`push_back` 在表的末尾添加一行。

| 下标 | 第 0 个坐标 | 第 1 个坐标 | 第 2 个坐标 |
| --- | ---: | ---: | ---: |
| `rows[0]` | 1 | 2 | 3 |
| `rows[1]` | 4 | 5 | 6 |

`rows[0].size()` 问第一行有几个数，答案是 3。`rows.size()` 问整张表有几行，答案是 2。`rows[1][0]` 先选第二行，再取它的第一个数，答案是 4。

**改一处，先猜结果，再运行。** 把第二行的 4 改成 9。输出变成 `3 2 9`，两处 `size()` 的值都没有变。

## 留出十个位置以后，有几行可以读？

`std::vector` 有两个容易混淆的数：**大小**是现在装了几个元素，**容量**是不重新申请内存的前提下最多能装几个。打开 [capacity.cpp](rows/capacity.cpp)，运行 `s05_capacity`。

```cpp
std::vector<int> ids;
ids.reserve(10);
std::cout << ids.size() << ' ';  // 此时还不能读 ids[0]。
ids.push_back(7);
std::cout << ids.size() << ' ';
ids.resize(3);                   // 容器现在装了 7、0、0。
std::cout << ids.size() << '\n';
```

预期输出是 `0 1 3`。

```text
执行 reserve(10) 以后：   大小 0，容量 10    [ ][ ][ ][ ][ ][ ][ ][ ][ ][ ]
执行 push_back(7) 以后：  大小 1，容量 10    [7][ ][ ][ ][ ][ ][ ][ ][ ][ ]
执行 resize(3) 以后：     大小 3，容量 10    [7][0][0][ ][ ][ ][ ][ ][ ][ ]
```

图里每个方括号是一个能放整数的位置。`reserve(10)` 只是提前申请了能放 10 个整数的内存，里面还没有任何元素，这时读 `ids[0]` 是错误的。`push_back(7)` 才真正放进一个元素。`resize(3)` 把元素个数调整到 3 个，不够的部分用 0 补上。两者的区别是：**`reserve` 只改容量，`resize` 改的是大小。**

**改一处，先猜结果，再运行。** 在 `reserve(10)` 后面加一句 `std::cout << ids.capacity() << '\n';`。本机会多打印一行 `10`。标准只保证这个数不小于 10。

容量用完以后再添加元素会发生什么？`vector` 必须找一块更大的内存，把所有元素搬过去，再释放旧的那块。这个过程叫**扩容**。如果不调用 `reserve`，从空数组开始连续 `push_back` 九个数，本机的容量依次是 1、2、4、4、8、8、8、8、16，每次装满就翻一倍。扩容有两个后果。第一，搬动元素要花时间。第二，元素换了地址，之前记下的指针、引用和迭代器全部作废，[第 3 章第 4 篇](../03-memory/4-view.md)的 `invalidate.cpp` 让你亲眼看过这个现象，下一篇会把规则列成表。

> 📝 **工程经验**：事先知道要放多少个元素时，真实工程一定会先 `reserve`。原因是这样整个过程只申请一次内存，中途不会扩容，既省掉了反复搬动，也保证了元素地址不变。Hector 在把一行数据组装成结果时（`src/core/table_impl.cpp`），先写 `row.fields.reserve(columns.size());`，再在循环里逐个 `emplace_back`。要取多少列在循环开始前就知道，所以容量一步到位。

## 列名和数值总是成对出现，如何一次放进去？

打开 [append.cpp](rows/append.cpp)，运行 `s05_append`。

```cpp
using Field = std::pair<std::string, int>;   // 一项结果由列名和整数值组成。
std::vector<Field> fields;
fields.push_back(Field{"price", 7});   // 先构造一对值，再交给容器。
fields.emplace_back("stock", 3);       // 把两个构造参数直接交给容器。

std::cout << fields.front().first << ' ' << fields.front().second << '\n';
std::cout << fields.back().first << ' ' << fields.back().second << '\n';
```

预期输出是两行，`price 7` 和 `stock 3`。

`std::pair<std::string, int>` 把两个值捆在一起，成员 `first` 是第一个值，`second` 是第二个值。`fields.back().second` 要从左往右读：先找到数组的最后一项，再取这一对值里的整数。想捆三个以上的值时用 `std::tuple`，它在第 6 章和参数包一起讲。

两种添加方式的输出完全一样，从屏幕上看不出任何差别。差别在于**谁来构造这一项，以及构造了几次**。

### 让 push_back 和 emplace_back 的差别显形

要看见差别，得让元素自己「报告」它是怎样被创建的。[emplace.cpp](rows/emplace.cpp) 里的 `Field` 在每个构造函数里打印一个词。运行 `s05_emplace`。

```cpp
struct Field {
    std::string name;
    Field(std::string text) : name(std::move(text)) { std::cout << "construct "; }
    Field(const Field& other) : name(other.name) { std::cout << "copy "; }
    Field(Field&& other) noexcept : name(std::move(other.name)) { std::cout << "move "; }
};

std::vector<Field> fields;
fields.reserve(2);                 // 先留好位置，避免扩容时的搬动干扰观察。
fields.push_back(Field{"price"});
std::cout << "| ";
fields.emplace_back("stock");
```

预期输出是 `construct move | construct`。三个构造函数分别是普通构造、拷贝构造和移动构造，它们在[第 4 章第 2 篇](../04-classes/2-lifetime.md)讲过。

竖线左边是 `push_back` 做的事，一共两步。

```text
push_back(Field{"price"})
  第 1 步：在容器外面构造一个临时的 Field        打印 construct
  第 2 步：容器把这个临时对象移动到自己的末尾      打印 move
  第 3 步：临时对象销毁

emplace_back("stock")
  第 1 步：容器直接在自己的末尾用 "stock" 构造一个 Field   打印 construct
```

`emplace_back` 接收的不是一个现成的元素，而是**构造元素所需的参数**。它把这些参数原样交给元素的构造函数，直接在容器末尾的那块内存上造出对象，省掉了一次移动。对 `Field` 这样的小类型，一次移动很便宜；对于构造代价高、或者根本不允许移动的类型，这个差别就有意义了。

**改一处，先猜结果，再运行。** 删掉 `fields.reserve(2);` 这一行。输出变成 `construct move | construct move`。竖线右边多出来的 `move` 不是 `emplace_back` 自己造成的：没有预留空间时，放第二个元素触发了扩容，容器把第一个元素搬到了新内存里。这个 `move` 是扩容的代价，也正是上一节建议先 `reserve` 的原因。

> 📝 **工程经验**：`emplace_back` 最适合「手里只有构造参数，还没有对象」的场合，这时它少写一层类型名，也少一次移动。Hector 的 `src/core/table_impl.cpp` 里是 `row.fields.emplace_back(schema_.columns()[c].name, ReadValue(c, id));`，两个实参分别是列名和这一列的值，容器直接用它们造出一项。如果手里已经有一个现成的对象，两种写法没有区别，用 `push_back` 更直白。还有一种只能用 `emplace_back` 的情况：元素是线程。Hector 的 `src/index/hnsw/hnsw_impl.cpp` 里有 `workers.emplace_back([&] { ... });`，它把一个 lambda 交给容器，容器就地造出一个执行这个 lambda 的线程，线程在第 8 章讲。

## 两头都要添加和删除时用什么？

`std::vector` 只擅长在末尾添加和删除。想在开头插入一个元素，它必须把后面所有的元素都往后挪一格。`std::deque` 是双端队列，两头都能快速进出。打开 [deque.cpp](rows/deque.cpp)，运行 `s05_deque`。

```cpp
std::deque<int> window{5};
window.push_back(7);     // 在末尾添加。
window.push_front(3);    // 在开头添加。vector 没有这个成员函数。
window.pop_back();       // 从末尾移走 7。
std::cout << window.front() << ' ' << window.back() << ' ' << window.size() << '\n';
```

预期输出是 `3 5 2`。三步之后，队列里依次是 3、5。

**改一处，先猜结果，再运行。** 把 `pop_back()` 改成 `pop_front()`。这次移走的是开头的 3，剩下 5、7，输出变成 `5 7 2`。

`deque` 的代价是它的元素不保证连续存放，所以不能像 `vector` 那样把整段数据当成一个数组交给别的函数。两个真实工程里它都不常见：Hector 没有使用，Infinity 在少数需要「先进先出并且元素地址不能变」的地方使用，例如任务调度器里的 `std::deque<std::atomic<u64>> worker_workloads_{};`（`src/scheduler/task_scheduler.cppm`）。标准库还有链表 `std::list` 和栈 `std::stack`，用法与这里类似，读到时查一下成员函数名就能看懂，本课不单独讲。

## 谁负责保存列名？

假设你把列名 `title` 的首字母改成大写。先前拿到这个名字的人，看到的是新名字还是旧名字？打开 [view.cpp](rows/view.cpp)，运行 `s05_view`。

```cpp
std::string name = "title";
std::string copy = name;          // 复制一份独立的文字。
std::string_view view = name;     // 只记住原来那段字符的位置和长度。
name[0] = 'T';                    // 只改一个字符，地址没变。
std::cout << copy << ' ' << view << '\n';
```

预期输出是 `title Title`。

```text
name   拥有一段字符：  T i t l e
copy   拥有另一段字符：t i t l e      （复制时的内容，之后与 name 无关）
view   不拥有字符，只记着「name 那段字符的起点，长度 5」
```

`std::string` 是文字的**主人**，它自己申请内存保存字符，销毁时释放。`std::string_view` 只是一个**视图**，里面只有一个位置和一个长度，不保存任何字符。程序在原位置改了一个字符，`copy` 不受影响，`view` 看到的是改过以后的内容。

视图的好处是便宜：创建和复制它不需要复制字符。代价是它依赖原来的字符串。原字符串销毁或者因为变长而重新申请内存以后，旧的视图就不能再用了，这和[第 3 章第 4 篇](../03-memory/4-view.md)讲的 `std::span` 是同一个道理。

**改一处，先猜结果，再运行。** 把 `std::string copy = name;` 挪到 `name[0] = 'T';` 之后。这时复制的是改过以后的内容，输出变成 `Title Title`。

> 📝 **工程经验**：函数只需要读一段文字、不需要保存它时，形参类型写成 `std::string_view`。原因是这样调用方无论手里是 `std::string`、双引号字面量还是别的字符串的一部分，都可以直接传进来，并且不发生复制。Hector 的 `Finish(std::string_view method, const absl::Status &status)`（`src/server/hector_service.cpp`）就是这样接收方法名的。反过来，如果函数要把文字存进成员变量长期保存，就必须存成 `std::string`，因为视图不负责让字符活着。

### 从一段文字里查找和截取

数据库的日志文件名形如 `wal-000042.log`，程序启动时要从文件名里取出中间的序号。打开 [string_ops.cpp](rows/string_ops.cpp)，运行 `s05_string_ops`。

```cpp
std::string name{"wal-000042.log"};
std::cout << name.starts_with("wal-") << ' ';   // 问它是不是以这段文字开头。

std::size_t dot = name.rfind('.');              // 从右往左找点号，得到它的下标 10。
std::string digits = name.substr(4, dot - 4);   // 从下标 4 开始，取 6 个字符。
std::cout << digits << ' ' << std::stoi(digits) << ' ';

std::cout << (name.find('#') == std::string::npos) << '\n';
```

预期输出是 `1 000042 42 1`。

```text
下标   0  1  2  3  4  5  6  7  8  9  10 11 12 13
字符   w  a  l  -  0  0  0  0  4  2  .  l  o  g
                  └─── substr(4, 6) ───┘
```

`find` 从左往右找，`rfind` 从右往左找，两者都返回找到的位置的下标。`substr(起点, 长度)` 截取一段，生成一个新的字符串。注意第二个参数是长度而不是终点，所以这里写 `dot - 4`，也就是 6。`std::stoi` 把由数字组成的文字转换成整数，前面的零被忽略。`std::size_t` 是标准库用来表示大小和下标的无符号整数类型。

最后一行最重要。查找失败时，`find` 返回一个特殊值 `std::string::npos`。它是 `std::size_t` 能表示的最大值，拿它当下标去用会出错。**每次查找以后，都要先和 `npos` 比较，确认找到了再用。**

字符串还支持用 `+` 拼接、用 `==` 和 `<` 比较。比较按字典顺序进行，`"abc" < "abd"` 成立。

**改一处，先猜结果，再运行。** 把文件名改成 `wal-000007.log`。输出变成 `1 000007 7 1`。

> 📝 **工程经验**：解析文件名时要先把格式检查完整，再去截取，因为目录里可能混着别的文件。Hector 的 `MatchSegmentName`（`src/storage/file_wal_impl.cpp`）先检查总长度、用 `name.starts_with(kSegmentPrefix)` 检查前缀、用 `name.ends_with(kSegmentSuffix)` 检查后缀，全部通过以后才 `name.substr(kSegmentPrefix.size(), kLsnDigits)` 取出数字部分，最后还要确认取出的每个字符都是数字。它的形参和返回的数字部分都是 `std::string_view`，整个过程没有复制任何字符。

下一篇请读[遍历与删除](2-traversal.md)。
