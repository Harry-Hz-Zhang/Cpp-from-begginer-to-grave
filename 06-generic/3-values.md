# 第 6 章 第 3 篇　表示「没有」「几选一」和「成功或失败」的类型

[回到本章目录](README.md)

前两篇学的是怎样写模板。这一篇学几个标准库已经写好的类模板，它们各自回答一个很具体的问题：结果可能不存在怎么办，一个位置可能装几种类型怎么办，函数可能失败怎么办。篇末再补三个现代 C++ 的小写法。

## [第 0 行与查不到是一回事吗？](values/missing.cpp)

回到本章开头的成绩表。把成绩换成查询找出的行号，道理相同。

没有 `std::optional` 的时候，人们用一个「特殊值」表示没找到，最常见的是 -1。这个约定有两个毛病。第一，它只存在于注释和程序员的记忆里，编译器不知道，忘了检查就会拿 -1 当下标去访问数组。第二，有些类型根本找不出一个能挪作他用的值，比如成绩，0 分和 -1 分都可能是合法数据。

`std::optional<T>` 把「有没有」和「是多少」分开保存。可以把它想成一个盒子外加一个标记：

```text
std::optional<int> found = 0;                std::optional<int> missing = std::nullopt;
┌──────────┬───────┐                         ┌──────────┬───────┐
│ 有值：是 │   0   │                         │ 有值：否 │  ？   │
└──────────┴───────┘                         └──────────┴───────┘
```

`s06_missing` 中的 `found` 装着整数 0，`missing` 里的 `std::nullopt` 表示没有值。打印时，`value_or(-1)` 只在没有值时选用备用数字，所以输出是 `0 -1`。容器里没有偷偷存入一个负数。

常用的操作只有下面几个。

| 写法 | 做什么 | 没有值时会怎样？ |
| --- | --- | --- |
| `opt.has_value()` 或者直接 `if (opt)` | 问有没有值。 | 得到假。 |
| `*opt` | 取出里面的值。 | 未定义行为，必须先检查。 |
| `opt.value()` | 取出里面的值。 | 抛出异常，`what()` 是 `bad_optional_access`。 |
| `opt.value_or(备用值)` | 有值取值，没有值取备用值。 | 得到备用值。 |
| `opt = std::nullopt;` 或 `opt.reset()` | 清空。 | 仍然是空的。 |

### [查找函数怎样说「没找到」？](values/optional_return.cpp)

`optional` 最常见的位置是函数的返回类型。运行 `s06_optional_return`。

```cpp
std::optional<int> find_row(int wanted) {
    int labels[]{2, 4, 6, 8};
    for (int row = 0; row < 4; ++row) {
        if (labels[row] == wanted) return row;
    }
    return std::nullopt;
}

int main() {
    if (const auto row = find_row(2)) {
        std::cout << "found " << *row << ' ';
    }
    if (const auto row = find_row(5)) {
        std::cout << "found " << *row << '\n';
    } else {
        std::cout << "missing\n";
    }
}
```

1. 返回类型 `std::optional<int>` 直接告诉调用方：这个函数可能给你一个下标，也可能什么都不给。
2. `return row;` 把一个 `int` 自动装进盒子。`return std::nullopt;` 返回一个空盒子。
3. `if (const auto row = find_row(2))` 把「调用、保存、判断有没有值」写在了一行。`optional` 放在条件里时，有值为真，没有值为假。
4. 找 2 时命中下标 0。请注意下标 0 也是「有值」，所以进入了 `if`。这正是 `optional` 比「用 0 或 -1 当特殊值」可靠的地方。

预期输出：

```text
found 0 missing
```

**改一处，先猜结果，再运行。** 把第一个条件改成 `if (const auto row = find_row(2); *row)`。这次判断的是盒子里的数而不是盒子有没有值，下标 0 被当成了假，`found 0` 不见了。这和本章开头成绩表里 `value_or(0)` 的错误是同一类：**判断「有没有」和判断「是不是 0」是两回事。**

> 📝 **工程经验**：函数「正常情况下也可能没有结果」时返回 `optional`，「出了错」时用下一篇的错误码或异常，不要混用。Hector 的 `src/common/row_filter_impl.cpp` 里，`std::optional<size_t> RowFilter::AllowedCountHint() const` 在没有设置过滤条件时返回 `std::nullopt`。没有过滤条件不是错误，只是「这个数字无从谈起」。如果这里返回 0，调用方就分不清「没有过滤」和「过滤以后一行都不剩」。

## [同一个单元格怎样装不同类型？](values/cell.cpp)

当我们已经知道格子里有值，接下来的问题可能是「这里装的是数字还是文字」。数据库的一个单元格就是这样：这一列是整数，那一列是字符串，可是处理它们的代码希望用同一种类型来接。

`std::variant<int, std::string>` 的意思是「这个对象在任一时刻装着 `int` 或者 `std::string` 当中的一种，并且自己记得装的是哪一种」。

```text
std::variant<int, std::string> cell = 7;         cell = std::string{"cat"};
┌──────────────┬─────────┐                       ┌──────────────┬─────────┐
│ 当前是第 0 种 │    7    │                       │ 当前是第 1 种 │  "cat"  │
└──────────────┴─────────┘                       └──────────────┴─────────┘
```

和第 4 章的继承相比，`variant` 的可选类型在尖括号里一次列全，不需要公共基类，也不需要 `new`，对象直接放在栈上或者容器里。

`s06_cell` 用 `std::variant<int, std::string>` 列出这两种选择。格子里起初装着整数 7，随后字符串 `cat` 替换了它。

```cpp
using Cell = std::variant<int, std::string>;
auto print = [](const auto& value) { std::cout << value << ' '; };
Cell cell = 7;
std::visit(print, cell);
cell = std::string{"cat"};
std::visit(print, cell);
```

两次打印都写成 `std::visit(print, cell)`。它会把格子里此刻保存的值交给 `print`。`print` 是上一篇讲过的泛型 lambda，它用 `const auto&` 接收参数，编译器会分别为整数和字符串各生成一份 `operator()`，`std::visit` 在运行时按当前类型挑一份调用，所以你能看到 `7 cat`。

### [已经知道列的类型，还需要写访问函数吗？](values/alternatives.cpp)

`s06_alternatives` 第一行直接用 `std::get<int>(value)` 读出整数 7。随后赋入字符串，`std::holds_alternative<int>(value)` 询问当前保存的是否还是整数。回答是 0，最后用 `std::get<std::string>(value)` 读出 cat。三个结果各占一行。

这几个函数各自回答一个问题。想知道类型是否匹配，就用 `holds_alternative`。已知类型，想取出对应的值，就用 `get`。想根据格子里当下的类型调用合适的函数，就用上一节的 `visit`。如果里面实际是字符串，强行按整数去 `get`，标准库会抛出 `std::bad_variant_access` 异常。

### [不确定类型时怎样安全地取值？](values/get_if.cpp)

「先问 `holds_alternative`，再 `get`」要写两步。`std::get_if` 把它们合成一步。运行 `s06_get_if`。

```cpp
std::variant<int, std::string> cell = std::string{"cat"};

if (const auto* text = std::get_if<std::string>(&cell)) {
    std::cout << *text << ' ';
}
if (const auto* number = std::get_if<int>(&cell)) {
    std::cout << *number << ' ';
} else {
    std::cout << "not int ";
}
std::cout << cell.index() << '\n';
```

1. `std::get_if<std::string>(&cell)` 接收的是 `variant` 的**地址**，所以要写 `&cell`。类型对得上，它返回指向里面那个值的指针；对不上，返回空指针。
2. 指针放在 `if` 的条件里，非空为真。这是第 2 章讲过的「带初始化的 if」的常见搭配。
3. `cell.index()` 报告当前装的是尖括号里的第几种，从 0 开始数。字符串排第二，所以是 1。

预期输出：

```text
cat not int 1
```

四种取值办法放在一起比较：

| 写法 | 类型不对时 | 什么时候用 |
| --- | --- | --- |
| `std::holds_alternative<T>(v)` | 返回假。 | 只想知道是不是。 |
| `std::get<T>(v)` | 抛出异常。 | 已经确定类型。 |
| `std::get_if<T>(&v)` | 返回空指针。 | 不确定类型，只关心其中一两种。 |
| `std::visit(函数, v)` | 不会不对，每种类型都要处理。 | 每一种类型都要处理。 |

> 📝 **工程经验**：要处理全部类型时优先用 `std::visit`，原因是以后往 `variant` 里加一种新类型，没处理它的 `visit` 会编译失败，编译器替你找出所有需要补代码的地方；用一串 `get_if` 的写法则会悄悄漏掉。Hector 在 `src/core/api.cppm` 第 22 行定义了 `using Value = std::variant<int64_t, float, std::string, std::vector<float>, SparseVector>;`，这就是它的「单元格」。把它转成网络协议格式时（`src/server/proto_convert.cpp` 第 199 行）用 `std::visit`，五种类型一个不落；而 `src/core/column_store_impl.cpp` 第 221 行只关心字符串，就写成 `if (const auto *s = std::get_if<std::string>(&v))`。

## [怎样让返回值要么是结果、要么是错误？](values/result.cpp)

`optional` 能说「没有」，却说不出「为什么没有」。解析一段文字失败时，调用方通常想知道原因。把上面两样东西组合一下就有办法了：返回一个 `variant`，成功时装结果，失败时装错误说明。运行 `s06_result`。

```cpp
struct Error {
    std::string message;
};

using ParseResult = std::variant<int, Error>;

ParseResult parse_dim(const std::string& text) {
    if (text.empty()) return Error{"empty text"};
    return std::stoi(text);
}

int main() {
    for (const char* text : {"768", ""}) {
        ParseResult result = parse_dim(text);
        if (const int* dim = std::get_if<int>(&result)) {
            std::cout << "dim=" << *dim << ' ';
        } else {
            std::cout << "error=" << std::get<Error>(result).message << '\n';
        }
    }
}
```

1. `Error` 是一个只装着说明文字的小结构体。
2. `ParseResult` 是 `std::variant<int, Error>` 的别名：要么是一个维度，要么是一个错误。
3. `parse_dim` 遇到空字符串返回 `Error`，否则用 `std::stoi` 把文字转成整数返回。两条 `return` 的类型不同，都会被自动装进 `variant`。
4. 调用方用 `get_if<int>` 判断成功还是失败。

预期输出：

```text
dim=768 error=empty text
```

### 标准库的现成版本：std::expected

这种「结果或错误」的类型太常用，C++23 把它做成了标准库的 `std::expected<T, E>`，`T` 是成功时的类型，`E` 是错误的类型。用它重写上面的函数是这样的：

```cpp
#include <expected>

std::expected<int, std::string> parse_dim(const std::string& text) {
    if (text.empty()) return std::unexpected("empty text");
    return std::stoi(text);
}

int main() {
    auto good = parse_dim("768");
    auto bad = parse_dim("");
    std::cout << good.has_value() << ' ' << *good << ' '
              << bad.has_value() << ' ' << bad.error() << '\n';
}
```

它的用法和 `optional` 几乎一样，多了一个 `error()` 用来取出错误。返回错误时要用 `std::unexpected(...)` 包一下，好让编译器分清你给的是结果还是错误。

**这段代码没有放进本章的示例目录，原因是本课程按 C++20 编译，而 `std::expected` 属于 C++23。** 在本机（Apple clang 21）上实测：用 `-std=c++20` 编译，报错 `no template named 'expected' in namespace 'std'`；改用 `-std=c++23`，编译通过并输出 `1 768 0 empty text`。想亲手试的话，把上面的代码补上 `<iostream>` 和 `<string>` 两个头文件，存成一个文件，在终端里用 `clang++ -std=c++23 文件名` 编译。

> 📝 **工程经验**：真实工程里这类类型有好几个名字，认出它们是同一个想法就行。Hector 用的是 Abseil 库的 `absl::StatusOr<T>`，例如 `src/common/byte_stream.cppm` 里的 `absl::StatusOr<uint32_t> ReadU32();`，意思是「读出一个 32 位整数，或者告诉你为什么读不出」。在 Hector 和 Infinity 的 `src` 目录里搜索 `std::expected`，一处都没有：这两个项目开工时编译器对 C++23 标准库的支持还不齐，而且它们已经有了自己的一套状态类型，全工程统一用一种比追新更重要。下一篇会带你亲手写一个 `StatusOr`。

## [怎样一次把几个成员拆成几个变量？](values/bind_struct.cpp)

下面三节是三个互不相关的小写法，都很短，在真实工程里都很常见。

函数想返回两个值时，可以返回一个结构体或者 `std::pair`。调用方拿到以后要写 `result.first`、`result.second`，名字毫无含义。**结构化绑定**让你当场给每个成员起名字。运行 `s06_bind_struct`。

```cpp
struct Hit {
    int id;
    float distance;
};

Hit nearest() { return {7, 0.5f}; }
std::pair<int, bool> insert_row(int id) { return {id, id >= 0}; }

int main() {
    auto [id, distance] = nearest();
    auto [row, ok] = insert_row(3);
    std::cout << id << ' ' << distance << ' ' << row << ' ' << ok << '\n';
}
```

1. `return {7, 0.5f};` 里的花括号按函数的返回类型构造对象，相当于 `return Hit{7, 0.5f};`。
2. `auto [id, distance] = nearest();` 按成员的声明顺序依次起名：第一个成员叫 `id`，第二个叫 `distance`。必须写 `auto`，不能写具体类型。
3. 对 `pair` 也一样，`first` 叫 `row`，`second` 叫 `ok`。

预期输出：

```text
7 0.5 3 1
```

方括号里名字的个数必须和成员个数相同。写成 `auto [id] = nearest();` 会报错 `type 'Hit' decomposes into 2 elements, but only 1 name was provided`。

[第 5 章第 3 篇](../05-standard/3-lookup.md)从 `map` 里取一项时写过的 `const auto& [id, count] = *counts.begin();` 就是它，遍历 `map` 时常写成 `for (const auto& [key, value] : table)`。`auto` 后面可以加 `&` 或 `const&`，表示这些名字是原对象成员的引用，不产生副本。

> 📝 **工程经验**：结构化绑定最大的用处是遍历键值对时让名字说人话。Hector 的 `src/core/fusion_impl.cpp` 第 33 行写 `for (const auto &[row_id, score] : scores)`，读的人立刻知道这张表是「行号到分数」。如果写成 `entry.first`、`entry.second`，每次都得回头去查这张表的定义。这里用 `const auto &` 而不是 `auto`，是为了不在每一轮循环里复制一份键和值。

## [返回类型为什么写在箭头后面？](values/trailing_return.cpp)

上一篇的 lambda 里见过 `[&]() -> int`。普通函数也可以把返回类型写在后面，这叫**尾置返回类型**。运行 `s06_trailing_return`。

```cpp
auto add(int a, int b) -> int { return a + b; }

template<class A, class B>
auto multiply(A a, B b) -> decltype(a * b) { return a * b; }

auto twice(int x) { return x * 2; }
```

1. `auto add(int a, int b) -> int` 和 `int add(int a, int b)` 完全等价。开头的 `auto` 只是占位，真正的返回类型在箭头后面。
2. `multiply` 展示了它真正有用的场合：返回类型要用到形参。`decltype(a * b)` 的意思是「`a * b` 这个式子的类型」。如果把它写在函数名前面，那时 `a` 和 `b` 还没有声明，编译器不认识。
3. `twice` 只写 `auto`、不写箭头，这是另一回事：让编译器根据 `return` 语句自己推断返回类型。上一篇的 `dispatch.cpp` 用的就是这种写法。

预期输出：

```text
7 3 8
```

`multiply(2, 1.5)` 是整数乘小数，`decltype(a * b)` 得出 `double`，结果是 3。

三种写法怎样选？普通函数照旧把返回类型写在前面，最容易读。lambda 需要指明返回类型时只能用箭头。返回类型依赖形参时用箭头加 `decltype`，或者干脆只写 `auto` 让编译器推断。有些项目规定所有函数一律用箭头写法，遇到了知道它和普通写法等价就行。

## [六个比较运算符能不能只写一行？](values/spaceship.cpp)

想让自己的结构体能排序、能放进 `std::set`、能用 `==` 比较，过去要手写 `<`、`<=`、`>`、`>=`、`==`、`!=` 六个运算符。C++20 起一行就够。运行 `s06_spaceship`。

```cpp
struct RowId {
    int segment;
    int offset;
    auto operator<=>(const RowId&) const = default;
};

RowId a{1, 9};
RowId b{2, 0};
std::cout << (a < b) << (a == b) << (a >= b) << ' ';
std::cout << ((a <=> b) < 0) << '\n';
```

1. `operator<=>` 叫**三路比较运算符**，因为样子像飞船，也有人叫它飞船运算符。「三路」指一次比较得出小于、等于、大于三种结果之一。
2. `= default` 让编译器按成员的声明顺序逐个比较：先比 `segment`，相同再比 `offset`。这种顺序叫字典序。
3. 有了这一行，六种比较全部可用。`a` 的段号 1 小于 `b` 的段号 2，所以 `a < b` 为真，另外两个为假。
4. `a <=> b` 的结果可以和 0 比较：小于 0 表示 `a` 排在前面，等于 0 表示相等，大于 0 表示 `a` 排在后面。

预期输出：

```text
100 1
```

**改一处，先猜结果，再运行。** 把 `(a == b)` 改成 `(a != b)`，输出变成 `110 1`。

成员的声明顺序在这里有了实际意义：把 `offset` 挪到 `segment` 前面，比较的先后就跟着变了。如果默认的字典序不是你想要的顺序，例如搜索结果要「先按距离、距离相同再按行号」，而成员恰好是先行号后距离，那就不能用 `= default`，要像[第 5 章](../05-standard/4-algorithm.md)那样自己写比较器。

> 📝 **工程经验**：一个类型要当 `std::map` 的键或者要排序，就给它一行默认的 `operator<=>`；只需要判断相等时写 `bool operator==(const T&) const = default;` 就够了，上一篇的 `hash_specialize.cpp` 就是这样。手写六个比较函数的坏处是以后加了成员容易漏改其中一两个，默认版本会自动把新成员算进去。Infinity 的 `src/planner/column_binding.cppm` 第 29 行是 `friend auto operator<=>(const ColumnBinding &lhs, const ColumnBinding &rhs) = default;`，紧接着第 38 行起又给它特化了 `std::hash`，所以这个类型在有序容器和哈希容器里都能当键。`friend` 在这里表示这个运算符是写在类里面的普通函数，两个参数地位相同。

## 这一篇讲了什么？

| 我想表达什么？ | 用哪个类型？ | 怎样取值？ |
| --- | --- | --- |
| 可能有一个值，也可能没有。 | `std::optional<T>` | 先 `if (opt)`，再 `*opt`；或者 `value_or`。 |
| 是几种类型当中的一种。 | `std::variant<A, B, ...>` | `std::visit` 处理全部；`std::get_if` 只看一种。 |
| 要么是结果，要么是出错原因。 | C++23 的 `std::expected<T, E>`；工程里常见 `absl::StatusOr<T>`。 | 先问成功没有，再取值或取错误。 |
| 固定几个不同类型的值打包在一起。 | 结构体、`std::pair`、`std::tuple` | 结构化绑定 `auto [a, b] = ...;`。 |

这些类型都不涉及「程序出错以后该怎么办」。下一篇请读[错误处理：异常、错误码与宏](4-errors.md)。
