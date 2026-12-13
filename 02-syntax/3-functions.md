# 第 2 章第 3 篇　函数

如果程序里有三处都要算一个数的平方，把 `x * x` 抄三遍也能工作。但是哪天要把算法换掉，就得找到全部三处一起改，漏掉一处就是一个错误。函数把一段计算起个名字收在一起，需要时按名字调用。

## 调用函数时，参数从哪里来，结果到哪里去？

打开 [square.cpp](functions/square.cpp)。

```cpp
float square(float value);          // 函数声明：告诉编译器有这样一个函数。

int main() {
    float dx{3};
    float dy{4};
    float x_squared = square(dx);   // 第一次调用返回 9。
    float y_squared = square(dy);   // 第二次调用返回 16。
    float distance_squared = x_squared + y_squared;
    std::cout << distance_squared << '\n';
}

float square(float value) {         // 函数定义：写出函数到底做什么。
    return value * value;
}
```

预期输出是 `25`。

读 `float square(float value)` 时分三段。最左边的 `float` 是返回类型，说明这个函数会交回一个 `float`。`square` 是函数名。圆括号里的 `float value` 是**形参**，是函数用来接收数据的变量。调用时写在圆括号里的 `dx` 叫**实参**，是调用方交出去的数据。

在 `return value * value;` 上设置断点，调试 `s02_square`，跟着下面的表走一遍。

| 程序停在哪里？ | value 是多少？ | 发生了什么？ |
| --- | --- | --- |
| 第一次停在 `return` | 3 | `main` 把 `dx` 的值复制给了形参 `value`。函数算出 9，交回给 `main`，由 `x_squared` 保存。 |
| 第二次停在 `return` | 4 | 这是一次全新的调用，`value` 是重新创建的。函数算出 16，由 `y_squared` 保存。 |

实参的值是**复制**给形参的。函数里无论怎样修改 `value`，`main` 里的 `dx` 都不会变。想让函数改到调用方的变量，需要第 3 章的引用或指针。

文件开头那一行以分号结尾、没有函数体的写法叫**函数声明**，文件末尾带花括号的完整写法叫**函数定义**。编译器从上往下读文件，读到 `main` 里的 `square(dx)` 时，它必须已经知道 `square` 接收什么、返回什么。声明就是提前把这些信息告诉它，定义可以放在后面，甚至放在另一个文件里。第 7 章会讲怎样把声明放进头文件、把定义放进源文件。

**改一处，先读报错。** 删掉第一行的函数声明再构建。编译器读到 `square(dx)` 时还不认识这个名字，会报 `use of undeclared identifier 'square'`。

这个例子特意把两次调用分成了两条语句。如果写成 `square(dx) + square(dy)`，结果仍然是 25。选读一点细节：C++ 没有规定加号两边的函数哪个先执行。这两个函数只做计算，谁先谁后都一样。只有当两个函数都会打印东西或者修改同一个变量时，才需要像这里一样分成两句来固定顺序。

## 找到了第一条，后面的行就不用再读了

打开 [early_return.cpp](functions/early_return.cpp)，运行 `s02_early_return`。

```cpp
int find_row(int wanted) {
    int labels[]{2, 4, 6, 8};
    for (int row = 0; row < 4; ++row) {
        if (labels[row] == wanted) {
            return row;   // 这句结束整个函数，同时把结果交给调用方。
        }
    }
    return -1;            // 本例约定 -1 表示没有匹配的行。
}

int main() {
    std::cout << find_row(4) << ' ' << find_row(5) << '\n';
}
```

预期输出是 `1 -1`。

`return` 不一定写在函数的最后一行。调用 `find_row(4)` 时，程序在下标 1 找到标签 4，立刻返回 1，循环剩下的两轮不再执行。调用 `find_row(5)` 时，程序看完四行都没有找到，循环正常结束，执行最后的 `return -1;`。

三个动作的范围要分清。`continue` 跳过本轮余下的语句。`break` 离开最近的一层循环或者 `switch`，函数里后面的语句还会执行。`return` 结束整个函数，程序回到调用它的位置。

用 -1 表示「没找到」是一种约定，调用方必须记得检查它。如果行号的类型是上一篇讲的无符号整数，-1 根本存不进去。第 6 章会改用 `std::optional`，它能明确表示「没有结果」。

> 📝 **工程经验**：真实工程的函数开头通常是一排「条件不满足就立刻返回」的检查，之后才是正文。这样写的原因是正文不用再套在一层又一层的 `if` 里面，读的人看完开头就知道这个函数在什么情况下不工作。Hector 的 `Engine::Open`（`src/core/engine_impl.cpp`）第一件事就是 `if (dir.empty()) { return absl::InvalidArgumentError("data_dir must not be empty"); }`，数据目录为空时直接带着错误信息返回。

## 同名函数是怎么区分的？

打开 [overload.cpp](functions/overload.cpp)，运行 `s02_overload`。

```cpp
namespace index_demo {
void add(int row) {
    std::cout << "one row: " << row << ' ';
}

void add(int first, int second) {
    std::cout << "two rows: " << first << ' ' << second << '\n';
}
}

int main() {
    index_demo::add(3);
    index_demo::add(3, 4);
}
```

预期输出是 `one row: 3 two rows: 3 4`。

两个函数都叫 `add`，编译器根据调用时实参的个数和类型选中其中一个，这叫**函数重载**。返回类型写成 `void`，表示这个函数不交回任何值。

只有返回类型不同是不够的。假如两个函数都叫 `f`、都接收一个 `int`，只是一个返回 `int`、一个返回 `double`，那么面对 `f(3)` 这句调用，编译器无从判断你要哪一个。本机的报错是 `functions that differ only in their return type cannot be overloaded`。

这个例子还用了 `namespace index_demo { ... }`，它定义了一个**命名空间**，把相关的名字收在一个范围里。在外面使用里面的名字时要写 `index_demo::add`，这和 `std::cout` 是同一种写法，`std` 就是标准库的命名空间。命名空间的用处是避免重名：两个库都可以有自己的 `add`，只要它们在不同的命名空间里。

## 调用方可以省略哪个参数？

打开 [defaults.cpp](functions/defaults.cpp)，运行 `s02_defaults`。

```cpp
// 搜索结果默认只取前 10 行。调用方也可以自己给出上限。
int result_count(int matches, int limit = 10) {
    return matches < limit ? matches : limit;
}

int main() {
    std::cout << result_count(20) << ' ' << result_count(20, 3) << '\n';
}
```

预期输出是 `10 3`。

形参后面的 `= 10` 是**默认参数**。调用方没有提供这个实参时，就用 10。`result_count(20)` 相当于 `result_count(20, 10)`。

`matches < limit ? matches : limit` 是一种压缩的 `if`。问号前面是条件，条件为真时整个式子的值是问号后面的 `matches`，为假时是冒号后面的 `limit`。这一句的意思是「取两者中较小的一个」。

默认参数只能从右往左连续地给。如果写成 `int f(int a = 1, int b);`，调用 `f(5)` 时编译器分不清这个 5 是给 `a` 还是给 `b`。本机的报错是 `missing default argument on parameter 'b'`。

**改一处，先猜结果，再运行。** 把第二次调用改为 `result_count(2, 3)`。命中的只有两条，输出变成 `10 2`。

> 📝 **工程经验**：默认参数适合用在「绝大多数调用者都用同一个值」的地方，这样常见的调用写起来短，特殊的调用也不用另写一个函数。Hector 的 `HnswIndex::SearchLayer`（声明在 `src/index/hnsw/hnsw.cppm`）最后一个形参是 `BuildLocks *locks = nullptr`。查询时不需要加锁，调用者省略这个参数；只有建索引时才传入真正的锁。默认值要写在声明里，因为调用方看到的是声明。

## 函数可以调用自己吗？

可以，这叫**递归**。打开 [recursion.cpp](functions/recursion.cpp)，运行 `s02_recursion`。

```cpp
// 计算 1 + 2 + ... + n。
int sum_to(int n) {
    if (n == 0) return 0;        // 终止条件。
    return n + sum_to(n - 1);    // 把问题变小一点，再交给自己。
}

int main() {
    std::cout << sum_to(4) << '\n';
}
```

预期输出是 `10`。

递归函数必须有两部分。一部分是**终止条件**，它不再调用自己，直接给出答案。另一部分把问题缩小一点，再调用自己。`sum_to(4)` 的执行过程是先一层一层往下问，问到底以后再一层一层把答案交回来。

```text
sum_to(4)  等  sum_to(3)  的结果，然后算 4 + ?
  sum_to(3)  等  sum_to(2)  的结果，然后算 3 + ?
    sum_to(2)  等  sum_to(1)  的结果，然后算 2 + ?
      sum_to(1)  等  sum_to(0)  的结果，然后算 1 + ?
        sum_to(0)  直接返回 0
      sum_to(1)  返回 1 + 0 = 1
    sum_to(2)  返回 2 + 1 = 3
  sum_to(3)  返回 3 + 3 = 6
sum_to(4)  返回 4 + 6 = 10
```

图里每缩进一层就是一次新的调用。每次调用都有自己的一份 `n`，互不干扰，所以外层的 4 在等待期间不会被内层的 3 覆盖。这些等待中的调用存放在哪里、为什么层数太多会让程序崩溃，[第 3 章第 2 篇](../03-memory/2-lifetime.md)的 `frames.cpp` 会用内存示意图讲清楚。

**改一处，先猜结果，再运行。** 把 `sum_to(4)` 改成 `sum_to(5)`，输出变成 `15`。请不要删掉终止条件来做实验，那样函数会无休止地调用自己，直到程序崩溃。

## 把「用哪个函数来算」当成参数

假设有一个函数负责遍历数据，但是具体对每一对数做加法还是乘法，要由调用方决定。打开 [fn_pointer.cpp](functions/fn_pointer.cpp)，运行 `s02_fn_pointer`。

```cpp
int add(int a, int b) { return a + b; }
int multiply(int a, int b) { return a * b; }

int apply(int (*op)(int, int), int a, int b) {
    return op(a, b);   // 通过指针调用，写法和直接调用函数一样。
}

int main() {
    std::cout << apply(add, 3, 4) << ' ' << apply(multiply, 3, 4) << '\n';
}
```

预期输出是 `7 12`。

`apply` 的第一个形参 `int (*op)(int, int)` 是全章最难读的一行，请从中间往两边读。中间的 `(*op)` 说明 `op` 是一个指针。右边的 `(int, int)` 说明它指向的东西接收两个 `int`。最左边的 `int` 说明那个东西返回 `int`。合起来，`op` 是一个**函数指针**，它指向「接收两个 `int`、返回 `int`」的函数。调用 `apply(add, 3, 4)` 时，函数名 `add` 直接当作实参传进去，`apply` 内部的 `op(a, b)` 实际执行的就是 `add(3, 4)`。

函数指针只能指向形参和返回类型完全吻合的函数。如果把一个只接收一个 `int` 的函数传给 `apply`，本机的报错里会有 `no known conversion from 'int (int)' to 'int (*)(int, int)'`，意思是「接收一个 `int` 的函数」不能转换成「指向接收两个 `int` 的函数的指针」。

指针本身要到第 3 章才讲，[第 3 章第 1 篇](../03-memory/1-address.md)末尾还会用 `using` 给函数指针类型起一个好读的名字。把一段操作交给别的代码去调用，这件事在第 5 章会换成 lambda 来做，在第 6 章会换成模板参数来做，函数指针是其中最原始的一种。

## 名字最前面的两个冒号

你已经见过 `std::cout` 和 `index_demo::add`，两个冒号左边是命名空间。真实代码里还有一种左边什么都不写的 `::`。运行 `s02_global_scope`，它对应 [global_scope.cpp](functions/global_scope.cpp)。

```cpp
const char* name() { return "global"; }   // 这个函数不在任何命名空间里。

namespace engine {
const char* name() { return "engine"; }

void report() {
    std::cout << name() << ' ';      // 先在当前命名空间里找，找到 engine::name。
    std::cout << ::name() << '\n';   // 开头的 :: 表示从最外层找。
}
}
```

预期输出是 `engine global`。返回类型 `const char*` 表示返回一段只读的文字，第 3 章会解释这个星号。

不在任何命名空间里的名字属于**全局范围**。在 `engine` 里面直接写 `name()`，编译器由近及远地找，先找到的是 `engine::name`。写成 `::name()` 是明确告诉编译器「跳过当前命名空间，直接到最外层去找」。

**改一处，先猜结果，再运行。** 把 `::name()` 前面的两个冒号删掉。输出变成 `engine engine`。

> 📝 **工程经验**：真实工程用开头的 `::` 来避免自己的函数和操作系统的函数重名。Hector 的 `Engine::Open`（`src/core/engine_impl.cpp`）里有一句 `const int fd = ::open(lock_path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);`。`Engine` 类自己有一个叫 `Open` 的函数，别的类还可能有小写的 `open`，写成 `::open` 就明确表示这里要调用的是操作系统提供的那个打开文件的函数。看到 `::` 开头的调用，基本可以断定它在调用操作系统或者 C 语言库的接口。

## static 写在三个位置，是三个意思

`static` 是 C++ 里含义最多的关键字之一。运行 `s02_static_kinds`，它对应 [static_kinds.cpp](functions/static_kinds.cpp)。

```cpp
static int twice(int x) { return x * 2; }   // 位置一：函数前面。

int next_id() {
    static int last{0};                      // 位置二：局部变量前面。
    return ++last;
}

struct Page {
    static int size_kb() { return 4; }       // 位置三：类的成员前面。
};

int main() {
    next_id();
    next_id();
    std::cout << twice(5) << ' ' << next_id() << ' ' << Page::size_kb() << '\n';
}
```

预期输出是 `10 3 4`。

| 写在哪里？ | 意思 | 在哪里细讲？ |
| --- | --- | --- |
| 函数或者全局变量前面 | 这个名字只在当前源文件里可见，别的源文件可以有同名的函数，互不冲突。 | 第 7 章讲多个源文件怎样合成一个程序。 |
| 函数里的局部变量前面 | 这个变量只初始化一次，函数返回以后它不消失，下次调用时还是上次留下的值。 | [第 3 章第 2 篇](../03-memory/2-lifetime.md)。 |
| 类的成员前面 | 这个成员属于整个类，不属于某一个对象，所以用「类名加两个冒号」来调用。 | [第 4 章第 1 篇](../04-classes/1-data.md)。 |

中间那个 3 最值得看。`next_id` 被调用了三次，`last` 依次变成 1、2、3。普通的局部变量每次调用都重新创建，`static` 的局部变量却一直活着。

**改一处，先猜结果，再运行。** 删掉 `static int last{0};` 里的 `static`。输出变成 `10 1 4`，因为每次调用 `last` 都从 0 重新开始。

和 `static` 同一类的关键字还有两个，这里各用一句话说明，[第 7 章](../07-build/README.md)讲完编译和链接以后你才能真正理解它们。`extern` 写在声明前面，表示「这个东西定义在别的源文件里，这里只是告诉编译器它存在」。`inline` 写在函数或变量前面，表示「这个定义允许在多个源文件里各出现一次」，放在头文件里的函数定义需要它。

> 📝 **工程经验**：把只在一个源文件里用的辅助函数藏起来，是为了防止两个源文件碰巧写了同名函数而在合成程序时冲突。真实工程达到这个目的更常用的写法是**匿名命名空间**，也就是不写名字的 `namespace { ... }`，花括号里的所有东西都只在本文件可见，效果和逐个加 `static` 相同，还能用在类型上。Hector 的 `src/core/fusion_impl.cpp` 开头就是 `namespace hector {` 紧跟着 `namespace {`，里面放着只有这个文件用的常量 `constexpr uint32_t kDefaultRrfK = 60;`。至于 `extern`，Hector 的 `src/server/main.cpp` 里有一处 `extern "C" const char *__asan_default_options()`，它告诉编译器按 C 语言的规则给这个函数命名，好让检查工具能找到它。

## 能在编译时算完的函数

上一篇讲过 `constexpr` 变量，它的值必须在编译时就能算出来。函数也可以标成 `constexpr`。运行 `s02_constexpr_fn`，它对应 [constexpr_fn.cpp](values/constexpr_fn.cpp)。

```cpp
constexpr int square(int x) { return x * x; }       // 编译期和运行期都能用。
consteval int cube(int x) { return x * x * x; }     // 只能在编译期调用。

int main() {
    constexpr int fixed = square(3);   // 编译期算出 9。
    static_assert(fixed == 9);         // 编译期检查，不成立就编译失败。
    int rows{4};
    int later = square(rows);          // rows 运行时才知道，这次调用在运行时执行。
    std::cout << fixed << ' ' << later << ' ' << cube(2) << '\n';
}
```

预期输出是 `9 16 8`。

`constexpr` 函数是「两用」的。实参在编译时就知道，并且结果被用在需要编译期常量的地方时，编译器直接把它算完，程序里只留下结果 9。实参要到运行时才知道，它就像普通函数一样在运行时执行。`consteval` 函数更严格，它**只能**在编译期调用。

`static_assert` 是编译期的检查。圆括号里的条件不成立时，程序根本编译不出来。它不产生任何运行时的代码。

**改一处，先读报错。** 把 `static_assert(fixed == 9)` 里的 9 改成 8。本机的报错是 `static assertion failed due to requirement 'fixed == 8'`，下面还有一行 `expression evaluates to '9 == 8'`，把实际算出的值也告诉了你。改回去以后，去掉最后一行 `// std::cout << cube(rows);` 开头的 `//`。报错是 `call to consteval function 'cube' is not a constant expression`，因为 `rows` 是运行时才确定的变量。

## 函数前面的双方括号是什么？

打开 [nodiscard.cpp](functions/nodiscard.cpp)，运行 `s02_nodiscard`。

```cpp
[[nodiscard]] bool save(int row) {
    return row >= 0;   // 返回 false 表示保存失败。
}

int main() {
    bool ok = save(7);
    // save(-1);
    [[maybe_unused]] int spare{0};
    std::cout << ok << '\n';
}
```

预期输出是 `1`。

两层方括号包起来的东西叫**属性**。它不改变程序做什么，只是给编译器的一条附加说明。它既不是数组，也不是第 5 章要讲的 lambda，后两者都只有一层方括号。

`[[nodiscard]]` 的意思是「这个函数的返回值不应该被丢掉」。`save` 用返回值报告成功还是失败，如果调用者只写 `save(-1);` 而不看结果，失败就被悄悄漏掉了。`[[maybe_unused]]` 的方向相反，它告诉编译器「这个变量暂时没有用到是有意的，不必警告」。

**改一处，先读警告。** 去掉 `// save(-1);` 开头的 `//` 再构建。程序仍然能编译和运行，但是构建窗口里多了一条警告：`ignoring return value of function declared with 'nodiscard' attribute`。

> 📝 **工程经验**：靠返回值报告错误的函数，最怕调用者忘记检查。给它们加上 `[[nodiscard]]`，「忘记检查」就从一个要上线以后才暴露的问题变成了编译时的一条警告。Infinity 的 `Status` 类（`src/common/status.cppm`）把查询成败的函数写成 `[[nodiscard]] bool ok() const { ... }`，整个工程里这个属性出现了九百多次。读 Infinity 源码时看到 `[[nodiscard]]`，直接跳过它读后面的返回类型就可以了。

下一篇请读[符号速查](4-symbols.md)。
