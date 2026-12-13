# 第 2 章第 1 篇　值与类型

这一篇先回答两个最基础的问题：变量是什么，类型为什么重要。然后依次讲怎样创建变量、怎样在类型之间转换、怎样处理文字，最后让程序从键盘读入数据。

## 变量是什么，类型为什么重要？

程序运行时要记住一些数，例如这张表有几行、当前算到了第几行。计算机把这些数放在内存里。**变量就是内存里一块有名字的空间**，你通过名字读它、改它。**类型规定了这块空间有多大，以及里面的内容应该怎样解释。**

光说定义不容易体会，先看一个类型不同、结果就不同的例子。运行 `s02_type_matters`，它对应 [type_matters.cpp](values/type_matters.cpp)。

```cpp
int whole{7};        // int 规定这块空间按整数解释。
double precise{7};   // double 规定这块空间按带小数的数解释。

std::cout << whole / 2 << ' ' << precise / 2 << ' ';
std::cout << sizeof(whole) << ' ' << sizeof(precise) << '\n';
```

预期输出是 `3 3.5 4 8`。

两个变量里放的都是 7，做的都是除以 2，结果却一个是 3，一个是 3.5。原因是类型决定了除法怎样算：两个整数相除，结果仍然是整数，小数部分直接丢掉；只要有一边是带小数的类型，结果就保留小数。

后两个数字来自 `sizeof`，它报告一个变量占几个字节。一个字节是 8 个二进制位，每一位只能是 0 或 1。在本机上，`int` 占 4 个字节，`double` 占 8 个字节。可以把内存想成下面这样。

```text
名字        类型      占用的字节数    里面的内容怎样解释
whole      int       4             整数 7
precise    double    8             带小数的数 7.0
```

图里的每一行是一个变量。左边是你在代码里写的名字，中间是它的类型和大小，右边是程序看待这块空间的方式。同样是「7」，在两块空间里保存的二进制内容并不相同，因为两种类型的保存规则不同。

所以 C++ 要求每个变量在创建时就确定类型，而且以后不能再换。编译器靠类型知道该留多大的空间、该用哪一种除法，也靠类型在你把文字当成数字用的时候及时报错。

**改一处，先猜结果，再运行。** 把两个 7 都改成 9。输出会变成 `4 4.5 4 8`。前两个数变了，后两个数没变，因为变量的大小只由类型决定，和里面放的是几没有关系。

## 四种最常用的类型

打开 [variables.cpp](values/variables.cpp)，运行 `s02_variables`。

```cpp
int rows{3};            // int 存整数，花括号给它初值 3。
float distance{1.5f};   // float 存带小数的数。末尾的 f 表示这个字面量按 float 处理。
bool visible{true};     // bool 只能表示真或假。
char group{'A'};        // char 存一个字符。单引号里的 A 是一个字符。

rows = rows + 1;        // 先算右边，再把结果写回左边的变量。
std::cout << rows << ' ' << distance << ' ' << visible << ' ' << group << '\n';
```

预期输出是 `4 1.5 1 A`。

读 `int rows{3};` 时分三段：`int` 是类型，`rows` 是名字，花括号里的 3 是初值。直接写在代码里的值叫**字面量**，例如这里的 `3`、`1.5f`、`true`、`'A'`。

`rows = rows + 1;` 不是数学里的等式。这里的等号表示「把右边算出的结果写进左边的变量」。程序先读出 `rows` 现在的 3，加一得到 4，再把 4 写回 `rows`。

输出里的 `1` 对应 `visible`。不加其他设置时，输出流用 1 表示真，用 0 表示假。

带小数的类型有两种。`float` 占 4 个字节，大约能保留 7 位有效数字。`double` 占 8 个字节，大约能保留 15 位有效数字。两者的精度都有限，所以不要指望小数计算的结果一位不差。

> 📝 **工程经验**：向量数据库里的向量坐标几乎都用 `float` 而不是 `double`。原因是一张表可能有上亿个坐标，每个坐标省 4 个字节，内存就能省一半，处理器一次能批量计算的坐标个数也翻倍。Hector 里计算距离的函数类型是 `using DistanceFn = float (*)(const float *a, const float *b, size_t dim);`（见 `src/distance/distance.cppm`），参数和返回值全是 `float`。这一行里的星号和 `using` 现在看不懂没关系，第 3 章会讲。

## 初始化和赋值分别发生在哪一行？

打开 [initialize.cpp](values/initialize.cpp)，运行 `s02_initialize`。

```cpp
int rows{};          // 第一次给整数一个值。空花括号把它初始化为 0。
int saved = 3;       // 带类型的这句也在创建变量。
std::cout << rows << ' ';

rows = saved;        // rows 已经存在，这句把 3 写回同一个变量。
rows += 2;           // 相当于 rows = rows + 2。
std::cout << saved << ' ' << rows << '\n';
```

预期输出是 `0 3 5`。

**初始化**是创建变量的同时给它第一个值，**赋值**是给已经存在的变量换一个值。区分的办法是看这一句前面有没有类型：有类型就是在创建变量。请在纸上画两个格子，分别写上 `rows` 和 `saved`，每执行一条语句就在对应的格子里写下当前的值。

| 执行完哪一行？ | rows 里是什么？ | saved 里是什么？ | 为什么？ |
| --- | --- | --- | --- |
| `int rows{};` | 0 | 还没有这个变量。 | 这一句有类型和名字，空花括号给这个整数初值 0。 |
| `int saved = 3;` | 0 | 3 | 这一句也在创建变量，等号在这里用于初始化。 |
| `rows = saved;` | 3 | 3 | 左边的变量已经存在，赋值把右边的值复制进去。 |
| `rows += 2;` | 5 | 3 | 只有左边的变量发生了变化。 |

程序只在执行到 `std::cout` 时才打印，所以你在表里算出的中间值不一定出现在屏幕上。

创建变量时有三种写法值得分清。`int rows{3};` 用花括号给初值。`int rows{};` 的初值是 0。只写 `int rows;` 声明一个普通的局部变量时，它里面是什么没有任何保证，读它的结果不可预测。打开编译警告以后，本机编译器会提示 `variable 'rows' is uninitialized when used here`。本课的示例一律用花括号写法，避免这个问题。

**改一处，先猜结果，再运行。** 把最后一句的 `+=` 改成 `=`。这次会打印 `0 3 2`，因为你直接用 2 替换了旧值。

> 📝 **工程经验**：真实工程喜欢在声明成员变量时就用花括号给初值，这样无论对象是怎样创建的，成员都不会带着不确定的内容。Infinity 的 `ColumnBinding` 结构体（`src/planner/column_binding.cppm`）里两个成员写成 `size_t table_idx{};` 和 `size_t column_idx{};`，空花括号保证它们从 0 开始。忘记初始化造成的错误很难查，因为程序有时碰巧得到 0，看起来一切正常，换一台机器才出错。

### 两个同名变量会打架吗？

打开 [scope.cpp](values/scope.cpp)，运行 `s02_scope`。

```cpp
int limit{2};
std::cout << limit << ' ';
{
    int limit{5};   // 这里创建了另一个变量，暂时遮住外层的同名变量。
    std::cout << limit << ' ';
}                   // 内层的 limit 到这里就结束了。
std::cout << limit << '\n';
```

预期输出是 `2 5 2`。

一对花括号围出一个范围，叫**作用域**。在某个作用域里创建的变量，只能在这对花括号之内使用，执行到右花括号时它就不存在了。内层花括号里又出现一次 `int`，说明这里又创建了一个变量，只是碰巧同名。编译器先在当前范围里找名字，找到的是内层的 5。内层花括号结束以后，外层的 2 又可以用原来的名字访问了。

**改一处，先猜结果，再运行。** 把内层的 `int limit{5};` 改成 `limit = 5;`。输出会从 `2 5 2` 变成 `2 5 5`。这一回从头到尾只有一个变量，两处代码改的是同一份值。以后读嵌套很深的代码，遇到一个变量名，先从当前花括号往外找它是在哪里创建的。

### 等号、双等号和小于号分别让程序做什么？

`rows = 3` 把数字写进变量。`rows == 3` 问现在的数字是不是 3。`rows != 3` 问它是不是与 3 不同。把 `if (rows == 3)` 错写成 `if (rows = 3)` 仍然能编译，后者会先把行数改成 3，再把赋进去的非零值当成真。本机编译器会给出一条警告 `using the result of an assignment as a condition without parentheses`，看到它就要回头检查是不是少写了一个等号。

读到 `<`、`<=`、`>`、`>=` 时，可以分别念成「小于」「小于或等于」「大于」「大于或等于」。要判断行号是否落在 0 到 2 之间，要分开写成 `0 <= row && row < 3`，中间的 `&&` 表示「并且」。不要照搬数学里的连写法 `0 <= row < 3`。按 C++ 的规则，它会先算左边的比较，得到真或假，再拿这个真假值去跟 3 比，结果永远为真。本机的编译器会直接拒绝这种写法，报错是 `chained comparison 'X <= Y < Z' does not behave the same as a mathematical expression`。

## 让编译器替我推断类型

打开 [deduction.cpp](values/deduction.cpp)，运行 `s02_deduction`。

```cpp
auto rows = 3;             // 编译器根据 3 推断出 int。
auto average = 3.0;        // 没有 f 后缀的小数字面量是 double。
rows += 1 / 2;             // 右边的整数除法先得出 0。
average += 1.0 / 2;        // 右边有一个 double，除法得出 0.5。
std::cout << rows << ' ' << average << '\n';
```

预期输出是 `3 3.5`。

`auto` 要求编译器在创建变量时根据初值决定类型。初值是 3，就得到 `int`。初值是 3.0，就得到 `double`。`auto` 只是让你少写几个字，变量有了类型以后，后面的赋值不会让它换类型。

第三行最容易出错。`1 / 2` 两边都是整数，按整数除法算出 0，所以 `rows` 没有变。第四行的 `1.0 / 2` 有一边是 `double`，结果是 0.5。

[division.cpp](values/division.cpp) 把这件事单独拿出来看，运行 `s02_division`。

```cpp
int rows{3};
int batches{2};
std::cout << rows / batches << ' ' << rows % batches << ' ';

double average = static_cast<double>(rows) / batches;
std::cout << average << '\n';
```

预期输出是 `1 1 1.5`。把三行数据分成两批，`/` 算出每批先放 1 行，`%` 算出还剩 1 行，`%` 叫取余数。想得到 1.5，就要在做除法之前先把其中一个数变成 `double`。

`static_cast<double>(rows)` 是一次**类型转换**：尖括号里写要转换成的类型，圆括号里写被转换的值。为什么这里用尖括号？因为尖括号里放的是一个类型而不是一个值，C++ 用尖括号专门表示「这里要填一个类型」。这种写法第 6 章讲模板时会解释来历，现在先把 `static_cast<类型>(值)` 当成固定格式。

**改一处，先猜结果，再运行。** 把转换改成 `static_cast<double>(rows / batches)`。输出变成 `1 1 1`。此时括号里的两个整数已经先做完了除法，丢掉的小数部分再也补不回来。

## 类型转换：编译器替我转，还是我自己明说？

### 把小数转换成整数，会四舍五入吗？

打开 [conversion.cpp](values/conversion.cpp)，运行 `s02_conversion`。

```cpp
double score{3.75};
int positive = static_cast<int>(score);
int negative = static_cast<int>(-score);
std::cout << positive << ' ' << negative << ' ' << score << '\n';
```

预期输出是 `3 -3 3.75`。小数转成整数时不会四舍五入，而是直接去掉小数部分，正数和负数都向零靠拢。转换产生的是一个新值，原来的 `score` 仍然是 3.75。

### 编译器什么时候悄悄替我转换？

上面的转换都是你自己写出来的。还有一些转换编译器会不声不响地替你做，这叫**隐式转换**。运行 `s02_narrowing`，它对应 [narrowing.cpp](values/narrowing.cpp)。

```cpp
double score{3.75};
int rows = score;       // 隐式转换：小数悄悄变成 3，编译器默认不报错。
double ratio = rows;    // 隐式转换：整数变成 3.0，这个方向不丢信息。
// int strict{score};   // 花括号初始化拒绝会丢信息的转换。
int strict{static_cast<int>(score)};  // 确实想丢掉小数时，用 static_cast 明说。
std::cout << rows << ' ' << ratio / 2 << ' ' << strict << '\n';
```

预期输出是 `3 1.5 3`。

第二行用等号把一个小数交给整数变量，0.75 就这样无声无息地丢了。这种会丢信息的转换叫**窄化**。第四行换成花括号以后，编译器不再放行。

**改一处，先读报错。** 去掉第四行开头的 `//` 再构建。本机编译器的报错是 `type 'double' cannot be narrowed to 'int' in initializer list`，意思是不能在花括号里把 `double` 窄化成 `int`。它还附带一条建议 `insert an explicit cast to silence this issue`，也就是让你像第五行那样写出 `static_cast`。这就是本课示例坚持用花括号初始化的第二个原因：它把「不小心丢了数据」变成了编译错误。

还有一种隐式转换特别隐蔽：有符号整数和无符号整数放在一起比较。无符号整数是只能表示零和正数的整数，下一节会细讲。如果写 `int negative{-1}; unsigned one{1};`，再打印 `negative < one`，本机得到的是 0，也就是「-1 小于 1」不成立。原因是比较之前，编译器把 -1 悄悄转成了无符号整数，它变成了一个极大的正数。打开警告以后编译器会提示 `comparison of integers of different signs`。

### 三种转换写法放在一起看

除了 `static_cast`，你在真实代码里还会见到另外三种写法。运行 `s02_casts`，它对应 [casts.cpp](values/casts.cpp)。这个例子提前用到了第 3 章才讲的引用（`const int&`）和指针（`const char*`），这里先照着读，把注意力放在三种转换各做了什么上。

```cpp
int whole = static_cast<int>(3.75);              // 值会按规则重新计算，3.75 变成 3。

int row{7};
const int& reader = row;                         // reader 是 row 的只读别名。
const_cast<int&>(reader) = 9;                    // 去掉只读限定，再写入。

std::uint32_t number{0x41424344};
const char* bytes = reinterpret_cast<const char*>(&number);   // 换一种类型看同一段内存。

std::cout << whole << ' ' << row << ' ';
std::cout << bytes[0] << bytes[1] << bytes[2] << bytes[3] << '\n';
```

本机的输出是 `3 9 DCBA`。

`const_cast` 只做一件事：去掉「只读」这个限制。`reader` 本来只能读不能写，转换以后才能写入 9。这样做只有在原来的变量本身可写时才合法，这里的 `row` 是普通变量，所以没有问题。

`reinterpret_cast` 一个字节都不改，只是告诉编译器「请把这段内存当成另一种类型来看」。`0x41424344` 是十六进制写法的整数，它的四个字节分别是 `0x41`、`0x42`、`0x43`、`0x44`，恰好是字母 A、B、C、D 的编码。按字符去看这四个字节，本机先看到的是 D。这说明本机把整数的低位字节放在前面，这种存放顺序叫小端序。换一台高位字节在前的机器，会看到 `ABCD`。第 9 章把整数写进文件时会专门处理字节顺序。

| 写法 | 它做什么？ | 什么时候用？ | 风险 |
| --- | --- | --- | --- |
| `static_cast<T>(x)` | 按语言规定的规则把值转换成另一种类型。 | 数值类型之间转换，绝大多数情况都用它。 | 小。可能丢精度，但行为是确定的。 |
| `const_cast<T>(x)` | 只去掉或加上只读限定。 | 调用一个忘了写 `const` 的旧接口时。 | 中。如果原对象本身是只读的，写入会出错。 |
| `reinterpret_cast<T>(x)` | 不改变任何字节，换一种类型解释同一段内存。 | 按字节读写内存、文件和网络数据时。 | 大。类型写错了编译器不会提醒。 |
| `dynamic_cast<T>(x)` | 运行时检查一个对象实际上是不是某种类型。 | 学完继承以后才用得到。 | 小。转换失败时会得到空指针。 |

第四种 `dynamic_cast` 依赖类的继承关系，[第 4 章第 3 篇](../04-classes/3-polymorphism.md)讲完多态以后再回来看这一行。除了这四种，你偶尔还会见到 `(int)score` 这种把类型写在圆括号里的旧写法。它从 C 语言沿用而来，编译器会自己从上面几种里挑一种来做，读代码的人看不出作者想要哪一种，所以新代码不这样写。

> 📝 **工程经验**：把转换拆成四种写法，是为了让危险的转换在代码里一眼就能搜到。审查代码时搜 `reinterpret_cast` 和 `const_cast`，就能把所有需要格外小心的地方找出来；`static_cast` 则可以放心略过。Hector 的 `src/core/fusion_impl.cpp` 里有一句 `fused.begin() + static_cast<std::ptrdiff_t>(keep)`，它把无符号的个数明确转成有符号整数再去做位置运算，避免的正是上一节说的有符号数与无符号数混用。

## 为什么把 0 减一反而得到 255？

打开 [unsigned_count.cpp](values/unsigned_count.cpp)，运行 `s02_unsigned_count`。

```cpp
std::uint8_t row{0};     // 恰好占 8 位的无符号整数。
--row;                   // 把 -1 存回 8 位无符号整数时，得到 255。
std::cout << static_cast<int>(row) << ' ';
++row;                   // 255 加一再存回原变量，结果又是 0。
std::cout << static_cast<int>(row) << '\n';
```

预期输出是 `255 0`。

**无符号整数**只能表示零和正数，不能表示负数。`std::uint8_t` 是恰好占 8 个二进制位的无符号整数，它只有 256 个可能的值，从 0 到 255。0 再减一没有更小的数可用，于是绕回到最大的 255。255 再加一又绕回 0。打印之前先转成 `int`，是因为输出流会把 8 位的整数当成一个字符来打印。

这会影响真实的循环。如果 `row` 是无符号整数，`row >= 0` 永远为真。拿它当倒序循环的结束条件，编号降到 0 以后循环不会停，下一次就会用一个极大的下标去访问数组。这个例子只观察算术结果，没有拿那个大数去读内存。

### 选读：给行号单独取一个名字

这一小节同时出现了类型别名、定长整数和两种常量，比前面的内容难一些。第一遍读不顺可以先跳过，学完第 4 章再回来。

行号从 0 开始，永远不会是负数，所以适合用无符号整数。Hector 给 32 位的无符号整数另起了一个名字叫 `RowId`，专门用来表示行号。打开 [row_id.cpp](values/row_id.cpp)，运行 `s02_row_id`。

```cpp
using RowId = std::uint32_t;   // 这两个名字表示同一种类型。

constexpr int bits = std::numeric_limits<RowId>::digits;
RowId last{6};
const auto next = last + 1u;
std::cout << "row=" << next << " bits=" << bits << '\n';
```

预期输出是 `row=7 bits=32`。

`using RowId = std::uint32_t;` 给已有的类型起了一个别名。以后看到 `RowId`，读代码的人立刻知道这个整数是行号，而不是别的什么数量。32 个二进制位一共能表示 4,294,967,296 个不同的值，从 0 数到 4,294,967,295。

`std::numeric_limits<RowId>::digits` 可以分两段读。尖括号指定要问的是哪种类型，最后的 `digits` 给出这种类型有多少个可用的数值位。这种「尖括号加两个冒号」的写法要到第 6 章讲模板、第 4 章讲静态成员以后才能完全解释，现在知道它在问「`RowId` 有几位」就够了。

`const` 和 `constexpr` 都表示「以后不能改」，区别在于值是什么时候确定的。`const` 只要求初始化以后不再修改，值可以来自运行中的计算，这里的 `next` 要等拿到 `last` 才能算。`constexpr` 更严格，它要求这个值在程序运行之前、编译的时候就能算出来。一种类型有多少位是固定的，所以 `bits` 可以写成 `constexpr`。`1u` 末尾的 `u` 表示这是无符号整数的字面量。

**改一处，先读报错。** 把 `const auto next` 改成 `constexpr auto next`。`last` 是运行时可以修改的变量，编译器会拒绝，本机的报错是 `constexpr variable 'next' must be initialized by a constant expression`。「常量表达式」就是编译时能算出结果的式子。

> 📝 **工程经验**：给整数起别名，是为了让函数签名自己说明每个参数的含义。Hector 在 `src/common/types.cppm` 里写了 `using RowId = uint32_t;` 和 `using Lsn = uint64_t;`，前者是行号，后者是日志序号。紧接着的一行是 `inline constexpr RowId kMaxRowsPerTable = 1U << 24U;`，它用 `constexpr` 把「单表最多一千六百多万行」这个上限固定在编译期。如果处处直接写 `uint32_t`，哪天想把行号扩成 64 位，就要在整个工程里逐个判断每个 `uint32_t` 是不是行号。

## 一个字符、一段文字和换行符怎样区分？

打开 [text.cpp](values/text.cpp)，运行 `s02_text`。

```cpp
std::string name{"row"};  // 双引号里是一段文字，name 保存一份可以修改的副本。
name += '7';              // 把一个字符追加到末尾。
std::cout << name << ' ' << name.size() << ' ' << name[0] << '\n';
```

预期输出是 `row7 4 r`。

单引号里的 `'7'` 是一个字符，双引号里的 `"row"` 是一段文字，也叫**字符串**。不带引号的 7 是整数，用来表示数量。三者不能混着理解。`std::string` 是标准库提供的字符串类型，用它之前要写 `#include <string>`。

`name.size()` 是这一章第一次出现的新写法：变量名后面跟一个点号，再跟一个带圆括号的名字。它的意思是「向 `name` 这个字符串询问它存了多少个字符」。像字符串这样自带一组操作的变量叫**对象**，点号后面的操作叫**成员函数**。这种写法的来历要到[第 4 章](../04-classes/README.md)才讲，现在先记住读法：点号左边是被询问的对象，右边是要它做的事。`name[0]` 取出第一个字符，方括号里的编号叫**下标**，从 0 开始数。

再打开 [characters.cpp](values/characters.cpp)，运行 `s02_characters`。

```cpp
char raw[]{"AB"};        // 字符数组保存 'A'、'B' 和结尾的零字符。
std::string word{"AB"};
std::cout << word.size() << ' ';      // 文字内容有两个字符。
std::cout << sizeof(raw) << ' ';      // 整个字符数组占三个字节。
std::cout << (raw[2] == '\0') << '\n';
```

预期输出是 `2 3 1`。

`char raw[]` 声明了一个字符数组，也就是连续放在一起的几个字符，数组在下一篇细讲。用 `"AB"` 初始化它时，编译器会在末尾多放一个值为零的结束字符 `'\0'`，用来标记文字到哪里结束。

```text
下标     0      1      2
内容    'A'    'B'    '\0'
```

图里的三格就是数组的全部内容。`sizeof(raw)` 把三格都算进去，所以是 3。`std::string` 的 `size()` 只数真正的文字，所以是 2。`'\0'` 是结束字符，`'\n'` 是换行字符，它们是两个不同的字符，反斜杠表示「后面这个字母有特殊含义」。

**改一处，先猜结果，再运行。** 把两个 `"AB"` 都改成 `"ABC"`，下标保持不变。输出变成 `3 4 0`，因为下标 2 现在放的是字母 C，结束字符挪到了下标 3。

## 让程序从键盘读入数据

到目前为止，所有的数都直接写在代码里，想换一个数就要改代码重新编译。`std::cin` 让程序在运行时向用户要数据。打开 [input_sum.cpp](values/input_sum.cpp)。

```cpp
int first{};
int second{};
std::cout << "two numbers: ";
std::cin >> first >> second;   // 从键盘读两个整数，依次放进两个变量。
std::cout << "sum=" << first + second << '\n';
```

运行 `s02_input_sum`。程序打印出 `two numbers: ` 以后会停住等你。**在 CLion 底部的运行窗口里点一下，敲 `3 4`，再按回车。** 你会看到 `sum=7`。

`std::cout << 值` 把值送出去，`std::cin >> 变量` 把读到的值放进变量，箭头的方向就是数据流动的方向。`>>` 会自动跳过空格和换行，所以两个数之间用空格隔开或者各占一行都可以。读到的文字会按变量的类型来解释，`first` 是 `int`，程序就按整数来读。

**换一种输入，先猜结果。** 重新运行，这次输入 `abc` 再回车。本机的输出是 `sum=0`。`abc` 不是整数，读取失败，`first` 被置为 0，后面的读取也不再进行。真实程序会检查读取是否成功，写法是 `if (std::cin >> first)`，下一篇讲完 `if` 你就能读懂它。

`>>` 读文字时遇到空格就停。想读一整行，要换成 `std::getline`。打开 [input_line.cpp](values/input_line.cpp)，运行 `s02_input_line`，输入 `top k results` 再回车。

```cpp
std::string word;
std::string rest;
std::cin >> word;              // >> 遇到空格就停，只读到第一个词。
std::getline(std::cin, rest);  // getline 一直读到行尾。
std::cout << '[' << word << "] [" << rest << "]\n";
```

预期输出是 `[top] [ k results]`。第一个方括号里只有 `top`。第二个方括号里是这一行剩下的全部内容，连 `k` 前面的那个空格也在里面，因为 `>>` 读完 `top` 就停在了空格之前。

这里藏着一个初学者常踩的坑。重新运行，只输入 `top` 就按回车。程序不会等你输入第二行，而是直接打印 `[top] []`。原因是 `>>` 读完 `top` 以后，你敲的那个回车还留在输入里，`getline` 一上来就遇到它，于是读到一个空行。

自动测试运行时没有人敲键盘。本章的 [CMakeLists.txt](CMakeLists.txt) 用 `echo '3 4' | 程序` 的写法把一行文字送给程序，竖线表示「把左边命令的输出当作右边程序的键盘输入」。你在终端里也可以这样运行自己的程序。

> 📝 **工程经验**：数据库服务器不会停下来等人敲键盘，它的输入来自启动时的命令行参数、配置文件和网络请求。Hector 的入口 `src/server/main.cpp` 第一件事就是调用 `absl::ParseCommandLine(argc, argv)` 解析命令行参数。之所以这样设计，是因为服务器要能被脚本自动启动，没有人守在旁边输入。`std::cin` 主要用在练习程序和命令行小工具里，但是「先读入、检查是否读对、再使用」这个顺序，在读文件和读网络数据时完全一样，第 5 章讲文件读写时会再用到 `>>` 和 `getline`。

下一篇请读[条件、循环与数组](2-flow.md)。
