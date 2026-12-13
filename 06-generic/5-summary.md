# 第 6 章 第 5 篇　读真实工程、小结、练习和自测

[回到本章目录](README.md)

## 读真实工程

这一节第一遍可以跳过。两个工程的源码不在本课程目录里，需要你自己另外下载；没有下载也不影响完成本章，下面引用到的代码都已经抄在讲义里了。

### 读一遍真实的返回语句

Hector 的 `src/index/top_k.cppm` 里有 `std::vector<Hit> Take() &&`。从左到右读，它返回一组命中记录，函数名叫 Take，调用时不传参数，调用者要愿意交出当前对象的内容。函数先把堆排好序，最后移出内部数组。[第 2 篇的 `consume.cpp`](2-advanced.md) 是它的缩小版。

在 `src/core/api.cppm` 里并排看 `Value` 和 `ScalarValue`。前者还可以保存向量，后者只列出整数、浮点数和字符串。再看 `src/core/filter_impl.cpp` 中的 `Compare`，找到 `std::visit` 最后一个参数 `cell`。这里的单元格使用的是哪一种类型？

```cpp
bool Compare(const ScalarValue &cell, CompareOp op, const ScalarValue &value) {
    return std::visit(
        [op, &value](const auto &c) {
            using T = std::decay_t<decltype(c)>;
            return CompareTyped(c, op, std::get<T>(value));
        },
        cell);
}
```

这七行把本章三篇的内容串在了一起，请按下面的顺序认：`std::visit` 把 `cell` 里当前装的值交给 lambda（第 3 篇）；lambda 的形参是 `const auto &c`，所以它是泛型 lambda（第 2 篇）；`std::decay_t<decltype(c)>` 求出 `c` 去掉引用和只读以后的类型，起名 `T`（第 1 篇）；`std::get<T>(value)` 按同一个类型从另一个单元格里取值（第 3 篇）。如果两个单元格装的类型不同，`std::get` 会抛出异常，所以调用它之前别处一定已经检查过类型一致。

再读 `src/common/status.h` 中的 `HECTOR_ASSIGN_OR_RETURN`。把它想象成三条展开后的语句。先把函数结果存进一个临时变量。如果结果包含错误，就从当前函数返回错误。成功时取出值赋给左边的变量。宏用行号给临时变量起名，所以在同一作用域同一行写两遍会重名。[第 4 篇](4-errors.md)已经逐行带读过它，第 11 章会用真实的 Abseil 库练习这种返回方式。

### 本章带读过的真实代码

| 真实代码 | 用到的写法 | 讲义位置 |
| --- | --- | --- |
| Infinity `meta_tree.cppm` 的 `MyHash` | 函数对象、成员函数模板、`std::apply`、泛型 lambda、包展开、折叠表达式、`decay_t` | [第 2 篇](2-advanced.md) |
| Hector `status.h` 的两个宏 | 多行宏、`do { } while (false)`、`##`、`__LINE__` | [第 4 篇](4-errors.md) |
| Infinity `exception.cppm` 的 `RecoverableError` | 自定义异常、把 `throw` 包进函数、默认参数 | [第 4 篇](4-errors.md) |
| Infinity `hnsw_common.cppm` 的 `DataIteratorConcept` | 概念、requires 表达式 | [第 1 篇](1-templates.md) |
| Infinity `singleton.cppm` | CRTP、局部静态变量 | [第 2 篇](2-advanced.md) |

## 本章小结

**必须掌握**（后面每一章都要用）：

1. 看到 `template<class T>`，能把 `T` 换成具体类型，写出编译器实际使用的函数或类。知道 `std::vector<int>` 的尖括号就是在给类模板填实参。
2. 知道模板对类型的要求来自函数体：代进去以后每一行都必须成立。能读懂 `template<std::integral T>` 这样的约束和 `constraints not satisfied` 报错。
3. 知道函数对象、lambda、普通函数都是可调用对象；能读懂 `std::function<void(std::size_t)>` 和 `template<class Fn>` 两种接收方式。
4. 会用 `std::optional`：返回它、检查它、取值。分得清「没有值」和「值是 0」。
5. 会用 `std::variant`：知道 `visit`、`get`、`get_if`、`holds_alternative` 各自回答什么问题。
6. 会写 `try`、`catch`、`throw`；知道异常抛出后局部对象会被析构；知道 `catch` 要先具体后笼统。
7. 能读懂返回 `Status` 或 `StatusOr<T>` 的函数，知道调用方必须检查。
8. 知道宏是编译前的文字替换；看到 `XXX_RETURN_IF_ERROR(...)` 和 `XXX_ASSIGN_OR_RETURN(...)` 能说出展开以后的三两条语句，并记得里面藏着 `return`。会用 `clang++ -E -P` 看展开结果。

**理解即可**（能读懂，暂时不要求会写）：

9. 非类型模板参数、全特化、偏特化、`typename` 用于依赖名、`if constexpr`。
10. 自己定义概念和 requires 表达式；类型萃取的 `_v`、`_t` 读法；`static_assert`；老代码里的 `enable_if`。
11. 参数包的三种省略号位置、包展开、折叠表达式的四种形态；`std::tuple` 和 `std::apply`。
12. 自定义异常类；断言和错误码的分工；`#`、`##`、`do { } while (false)` 各自的用途。
13. 结构化绑定、尾置返回类型、默认的三路比较；`std::expected` 是 C++23 的内容，本课程的 C++20 配置下不能用。

**第一遍可以跳过**（读真实工程时反复遇到再回来）：

14. 转发引用、`std::forward`、引用折叠；成员函数后面的 `&&`。
15. CRTP。

## 动手练习

每道练习都新建一个文件，并在本章的 [CMakeLists.txt](CMakeLists.txt) 里加三行，做法见[第 1 章的动手练习](../01-clion/workshop.md)第 3 步。下面的预期输出都是用参考解在本机实际运行得到的。

**练习 1：写一个函数模板。** 新建 `templates/my_larger.cpp`，目标名 `s06_my_larger`。写一个函数模板 `larger(a, b)`，返回两个值里较大的那个。依次用 `(3, 7)`、`(2.5, 1.5)`、两个 `std::string`（`"cat"` 和 `"dog"`）调用它并打印。应该看到 `7 2.5 dog`。然后试一试 `larger(3, 2.5)`，读懂报错里的 `deduced conflicting types for parameter 'T' ('int' vs. 'double')`，想两种办法让它通过编译。

**练习 2：写一个类模板。** 新建 `templates/my_range.cpp`，目标名 `s06_my_range`。写一个类模板 `Range<T>`，有 `low`、`high` 两个成员和一个成员函数 `contains(x)`，当 `low <= x` 并且 `x <= high` 时返回真。创建 `Range<int>{1, 5}` 和 `Range<double>{0.5, 1.5}`，分别问它们是否包含 3 和 2.0。应该看到 `1 0`。

**练习 3：返回 optional。** 新建 `values/my_table_name.cpp`，目标名 `s06_my_table_name`。写函数 `std::optional<std::string> table_name(int id)`：编号 1 返回 `"books"`，编号 2 返回空字符串（这张表确实存在，只是名字为空），其他编号返回 `std::nullopt`。在 `main` 里依次查询 1、2、3，有值时把名字放在方括号里打印，没有值时打印 `missing`。应该看到 `[books] [] missing`。想一想：如果用「空字符串表示没找到」的老办法，编号 2 会被怎样误判？

**练习 4：折叠表达式。** 新建 `templates/my_count_positive.cpp`，目标名 `s06_my_count_positive`。写一个可变参数的函数模板 `count_positive(values...)`，返回实参里大于 0 的有几个。用 `(3, -1, 2.5, 0)` 和空的实参列表各调用一次。应该看到 `2 0`。提示：被重复的样式可以是 `(values > 0 ? 1 : 0)`；因为要支持空的实参列表，折叠必须带初始值。

**练习 5：用宏把错误往上交，再亲眼看它展开。** 新建 `errors/my_steps.cpp`，目标名 `s06_my_steps`。从 `return_if_error.cpp` 里复制 `Status` 和 `RETURN_IF_ERROR`。写函数 `Status step(int n, bool good)`，它先打印 `step` 加编号再加一个空格，`good` 为假时返回消息为 `failed at 编号` 的错误（数字转文字可以用 `std::to_string`）。再写 `Status run(bool second_good)`，用宏依次执行第 1、2、3 步，其中第 2 步的成败由参数决定。`main` 先打印 `run(true).ok()`，换行，再打印 `run(false).message`。应该看到两行：`step1 step2 step3 1` 和 `step1 step2 failed at 2`。最后用 `clang++ -std=c++20 -E -P errors/my_steps.cpp | tail -n 12` 看 `run` 展开以后的样子，数一数里面有几个 `return`。

## 自测题

**问题 1。** 有模板 `template<class T> T twice(T x) { return x + x; }`。写出 `twice(2)` 和 `twice(std::string{"ab"})` 各自对应的实例化函数签名和结果。`twice("ab")` 能通过编译吗？

<details>
<summary>查看答案</summary>

`twice(2)` 对应 `int twice(int x)`，结果是 4。`twice(std::string{"ab"})` 对应 `std::string twice(std::string x)`，结果是 `"abab"`。`twice("ab")` 不能通过编译：这时 `T` 被推断成 `const char*`，代进去以后 `x + x` 是两个指针相加，不成立。模板本身不限制类型，但是代入以后函数体的每一行都必须成立。

</details>

**问题 2。** `std::optional<int> row = 0;` 之后，`if (row)` 和 `if (*row)` 各是真还是假？哪一个才是在问「找到了没有」？

<details>
<summary>查看答案</summary>

`if (row)` 为真，因为盒子里有值。`if (*row)` 为假，因为取出来的值是 0。问「找到了没有」应该用前者，或者写 `row.has_value()`。后者问的是「找到的那个数是不是非零」，会把第 0 行误判成没找到。

</details>

**问题 3。** 宏 `#define DOUBLE(x) x + x`，表达式 `DOUBLE(3) * 2` 的值是多少？应该怎样改这个宏？

<details>
<summary>查看答案</summary>

展开以后是 `3 + 3 * 2`，先算乘法，结果是 9，而不是期望的 12。应改成 `#define DOUBLE(x) ((x) + (x))`：每个参数加括号，整个宏体再加括号。更好的办法是不用宏，写一个函数模板。

</details>

**问题 4。** 下面的代码打印什么？为什么？

```cpp
try {
    throw std::out_of_range("too large");
} catch (const std::exception& e) {
    std::cout << "A";
} catch (const std::out_of_range& e) {
    std::cout << "B";
}
```

<details>
<summary>查看答案</summary>

打印 `A`。`catch` 从上往下找第一个类型对得上的，`std::out_of_range` 继承自 `std::exception`，第一个就对上了，第二个永远轮不到，编译器还会为此给出警告。应该把更具体的 `std::out_of_range` 放在前面。

</details>

**问题 5。** 读 Hector 时看到 `HECTOR_RETURN_IF_ERROR(wal_->Append(record));`。用普通的 C++ 语句说出它做了什么。它能不能用在返回类型是 `void` 的函数里？能不能用在返回 `int` 的函数里？

<details>
<summary>查看答案</summary>

它相当于：

```cpp
if (absl::Status s = wal_->Append(record); !s.ok()) {
    return s;
}
```

调用 `wal_->Append(record)`，得到一个状态；如果不是成功，当前函数立刻带着这个状态返回；成功就继续执行下一行。因为展开结果里有 `return 一个 Status;`，它只能用在返回类型是 `absl::Status`，或者能由 `absl::Status` 转换而来的类型（例如 `absl::StatusOr<T>`）的函数里。`void` 函数和返回 `int` 的函数里都不能用，编译会失败。

</details>

**问题 6。** 同样是限制「只接受整数」，`template<std::integral T>` 相比完全不加限制的 `template<class T>`，对使用者有什么好处？

<details>
<summary>查看答案</summary>

不加限制时，传错类型的报错出现在模板内部某一行用不了的操作上，使用者要读懂模板的实现才知道错在哪。加了概念以后，报错出现在调用处，并且直接说明「哪个类型不满足哪个概念」。此外，概念写在声明里，读声明的人不用看函数体就知道这个模板对类型有什么要求。

</details>

下一章请打开[把一个程序拆成几个文件](../07-build/README.md)。
