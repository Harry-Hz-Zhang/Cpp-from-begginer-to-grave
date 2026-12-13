# 第 2 章第 2 篇　条件、循环与数组

上一篇的程序都是从上到下一条一条执行的。这一篇让程序学会两件事：根据条件决定执行哪一段，以及把同一段代码重复执行很多遍。

## 同样的三个数，为什么圆括号会改变结果？

打开 [precedence.cpp](values/precedence.cpp)，运行 `s02_precedence`。

```cpp
int start{2};
int rows{3};
int width{3};
int position = start + rows * width;    // 先算 3 行一共占几个位置，再加起点。
int other = (start + rows) * width;     // 先把起点和行数相加，这次连起点也乘了 3。
std::cout << position << ' ' << other << '\n';
```

预期输出是 `11 15`。

一个式子里有多个运算符时，C++ 按固定的先后顺序计算，这叫**运算符优先级**。乘法和除法先于加法和减法，这一点和数学一样，所以第一个式子是 2 加 9。圆括号可以改变分组，第二个式子先算出 5 再乘 3。

优先级的完整表格很长，没有必要背下来。只要记住一条习惯：**拿不准先后顺序时就加圆括号。**多写一对括号不影响运行速度，却能让读代码的人不用猜。

## 让程序选择走哪一段

打开 [filter.cpp](flow/filter.cpp)，运行 `s02_filter`。

```cpp
bool deleted{false};
int group{7};
int wanted{7};

if (!deleted && group == wanted) {
    std::cout << "include\n";
} else {
    std::cout << "skip\n";
}
```

预期输出是 `include`。

`if` 后面的圆括号里是一个条件，它算出来要么是真，要么是假。条件为真时执行紧跟着的花括号，为假时执行 `else` 后面的花括号。

这个条件由三个运算符组成。`!` 表示取反，`deleted` 是假，`!deleted` 就是真。`==` 比较两边是否相等。`&&` 表示「并且」，要求左右两边同时为真。这一行没有被删除，分组也等于想找的 7，所以两个条件都成立。与 `&&` 相对的是 `||`，表示「或者」，只要有一边为真就成立。

**改一处，先猜结果，再运行。** 把 `wanted` 改成 8。第二个条件不成立，程序改走 `else` 分支，打印 `skip`。

### 条件右边的函数一定会执行吗？

打开 [short_circuit.cpp](flow/short_circuit.cpp)，运行 `s02_short_circuit`。

```cpp
bool matches() {
    std::cout << "checked ";
    return true;
}

int main() {
    bool visible{false};
    if (visible && matches()) {
        std::cout << "include\n";
    } else {
        std::cout << "skip\n";
    }
}
```

预期输出是 `skip`。`matches` 是一个函数，函数在下一篇细讲，这里只要知道它一被调用就会打印 `checked`。

输出里没有 `checked`，说明 `matches` 根本没有被调用。原因是 `&&` 左边已经是假，无论右边是什么，整个条件都是假，程序就不再去算右边。这叫**短路求值**。`||` 也一样，左边为真时就跳过右边。

**改一处，先猜结果，再运行。** 把 `visible` 改成 `true`。输出变成 `checked include`。

> 📝 **工程经验**：短路求值不只是为了省时间，它经常用来保护右边的操作。真实代码里到处是「先确认东西存在，再去用它」的写法。Hector 的 `src/core/snapshot_impl.cpp` 里有一句 `if (graph && graph->DeletedNodes(tombstones_) * 5 > graph->Size())`。`graph` 是一个可能为空的指针，如果它是空的，`&&` 左边为假，右边那个通过指针取数据的操作就不会执行，程序也就不会因为访问空指针而崩溃。把两个条件的顺序写反，保护就失效了。指针在第 3 章讲。

### if 的圆括号里出现分号，是什么意思？

先看一段你现在就能写出来的代码。

```cpp
int row = find_row(6);
if (row >= 0) {
    std::cout << "found " << row << ' ';
}
// 从这里往下，row 仍然可以使用，尽管它已经没用了。
```

这段代码能工作，但是 `row` 在 `if` 结束以后还活着。函数一长，后面的代码可能误用这个早该作废的变量，或者想再起同样的名字时发现已经被占用。C++ 允许把声明写进 `if` 的圆括号里。运行 `s02_if_init`，它对应 [if_init.cpp](flow/if_init.cpp)。

```cpp
if (int row = find_row(6); row >= 0) {
    std::cout << "found " << row << ' ';
} else {
    std::cout << "missing ";   // else 分支里也能用 row。
}
if (int row = find_row(5); row >= 0) {   // 上面的 row 已经不存在，可以再用同一个名字。
    std::cout << "found " << row << '\n';
} else {
    std::cout << "missing\n";
}
```

预期输出是 `found 2 missing`。`find_row` 在一组标签 2、4、6、8 里找指定的数，找到就返回它的下标，找不到返回 -1。

圆括号里的分号把它分成两段。分号前面声明并初始化一个变量，分号后面才是真正的条件。这个变量在 `if` 和 `else` 两个分支里都能用，整个 `if` 语句结束时它就不存在了。

**改一处，先猜结果，再运行。** 把 `find_row(6)` 改成 `find_row(8)`。8 在下标 3，输出变成 `found 3 missing`。再试着在第一个 `if` 语句结束之后加一句 `std::cout << row;`，编译器会报 `use of undeclared identifier 'row'`，意思是这个名字在这里没有声明过。

> 📝 **工程经验**：这种写法在真实工程里专门用来检查「上一步有没有出错」。Hector 的 `src/common/byte_stream_impl.cpp` 里有一句 `if (absl::Status status = reader.ReadBytes(bytes); !status.ok()) { return status; }`。分号前面把读取的结果存进 `status`，分号后面问它是不是失败了，失败就立刻返回。这样做的原因是 `status` 只在检查的这一刻有用，把它关在 `if` 里，下一次读取可以继续用 `status` 这个名字，不用起 `status2`、`status3`。第 6 章讲错误处理时，你会看到 Hector 的一个宏展开以后就是这一行。

## 怎样给一组固定选项取名字？

向量数据库支持好几种计算距离的方式。如果用数字 0 和 1 来代表它们，读代码的人只能去猜 0 是哪一种。打开 [metric.cpp](flow/metric.cpp)，运行 `s02_metric`。

```cpp
enum class Metric { SquaredDistance, InnerProduct };

int main() {
    Metric selected{Metric::SquaredDistance};
    switch (selected) {
        case Metric::SquaredDistance:
            std::cout << "squared distance\n";
            break;  // 离开 switch，避免继续执行下一段。
        case Metric::InnerProduct:
            std::cout << "inner product\n";
            break;
    }
}
```

预期输出是 `squared distance`。

`enum class Metric { ... }` 定义了一种新的类型叫 `Metric`，它只有花括号里列出的两个取值。这种类型叫**枚举**。这里的 `class` 只是这个写法的一部分，和第 4 章要讲的类没有关系。使用选项时要写成 `Metric::SquaredDistance`，两个冒号左边是枚举类型，右边是其中一个选项。

`switch` 拿圆括号里的值依次和每个 `case` 比较，从匹配的那个 `case` 开始往下执行。每个分支末尾的 `break` 让程序离开整个 `switch`。

**改一处，先猜结果，再运行。** 把 `selected` 的初值改成 `Metric::InnerProduct`，输出变成 `inner product`。改回来以后再做第二个实验：删掉第一个 `break;`。输出变成两行，先是 `squared distance`，接着是 `inner product`。没有 `break` 时，程序执行完一个分支会径直走进下一个分支，这几乎总是写漏了。

`switch` 还有一个可选的 `default:` 分支，所有 `case` 都不匹配时执行它。对 `enum class` 做 `switch` 时，如果每个选项都写了 `case`，就不需要 `default`。这样做有一个好处：以后给枚举新增选项时，编译器会用 `enumeration value ... not handled in switch` 这条警告提醒你哪些 `switch` 漏了新选项。

### enum 和 enum class 差在哪里？

`enum class` 是 C++11 加入的写法。更早的写法没有 `class` 这个词，你在老代码里会见到。运行 `s02_enum_plain`，它对应 [enum_plain.cpp](flow/enum_plain.cpp)。

```cpp
enum Color { Red, Green };                                        // 旧式枚举。
enum class RecordType : std::uint8_t { Insert = 1, Delete = 7 };  // 新式枚举。

int plain = Green;                                // 旧式枚举可以直接当整数用，这里得到 1。
// int bad = RecordType::Delete;                  // enum class 不会悄悄变成整数。
int code = static_cast<int>(RecordType::Delete);  // 必须明说，才能得到 7。
RecordType back = static_cast<RecordType>(1);     // 从整数转回枚举也要明说。
std::cout << plain << ' ' << code << ' ' << (back == RecordType::Insert) << ' ';
std::cout << sizeof(RecordType) << '\n';
```

预期输出是 `1 7 1 1`。

| 比较项 | 旧式 `enum` | `enum class` |
| --- | --- | --- |
| 使用选项时怎么写？ | 直接写 `Green`。 | 必须写 `RecordType::Delete`。 |
| 两个枚举能有同名选项吗？ | 不能，选项名都落在外面，会冲突。 | 能，选项名各自收在自己的类型里。 |
| 会悄悄变成整数吗？ | 会。 | 不会，必须写 `static_cast`。 |

枚举在内存里其实就是一个整数。不指定时，第一个选项是 0，后面依次加一，所以 `Green` 是 1。`Insert = 1, Delete = 7` 用等号给选项指定了数值。类型名后面的 `: std::uint8_t` 指定用哪一种整数来保存它，这里选了 8 位的无符号整数，所以 `sizeof` 报告 1 个字节。

**改一处，先读报错。** 去掉 `int bad` 那一行开头的 `//`。本机的报错是 `cannot initialize a variable of type 'int' with an rvalue of type 'RecordType'`，意思是不能用一个 `RecordType` 的值去初始化 `int` 变量。

> 📝 **工程经验**：枚举一旦要写进文件或者通过网络发出去，就必须指定底层类型和每个选项的数值。原因是文件里存的是整数，如果今天 `Delete` 是 7，明天有人在它前面插了一个新选项让它变成 8，旧文件就全读错了。Hector 的 `src/core/wal_codec.cppm` 里有 `enum class WalRecordType : uint16_t { kCreateDatabase = 1, kDropDatabase = 2, ... }`，每个选项的数值都写死，底层类型固定为 16 位。Infinity 的错误码 `enum class ErrorCode : long`（`src/common/status.cppm`）也是每一项都写明数值。

## 怎样跟着下标读一轮循环？

一条向量有三个坐标，想把它们依次打印出来，可以写三句几乎一样的 `std::cout`。如果向量有 768 个坐标呢？循环让同一段代码重复执行。先看一个循环里要用到的小工具，打开 [counter.cpp](flow/counter.cpp)，运行 `s02_counter`。

```cpp
int i{2};
int before = i++;   // 保存旧值 2。执行完这句，i 是 3。
std::cout << before << ' ' << i << ' ';

int after = ++i;    // 先把 i 加到 4，再把新值交给 after。
std::cout << after << ' ' << i << '\n';
```

预期输出是 `2 3 4 4`。`i++` 和 `++i` 都让变量加一，区别在于这个式子交出去的是加一之前还是加一之后的值。单独写成一句 `++i;` 时，两种写法没有区别。

再打开 [coordinates.cpp](flow/coordinates.cpp)，运行 `s02_coordinates`。

```cpp
float coordinates[3]{2, 4, 6};  // 这个数组连续存放三个 float。
for (int i = 0; i < 3; ++i) {
    std::cout << i << '=' << coordinates[i] << ' ';
}
std::cout << '\n';
```

预期输出是 `0=2 1=4 2=6`。

`float coordinates[3]` 声明了一个**数组**，也就是连续放在一起的三个同类型的值。方括号里的编号叫下标，长度为 3 的数组只有 0、1、2 三个下标可以用。

```text
下标           0      1      2
coordinates   2      4      6
```

`for` 的圆括号被两个分号分成三段。第一段 `int i = 0` 只在开始时执行一次。第二段 `i < 3` 是条件，每一轮开始之前都要检查。第三段 `++i` 在每一轮结束时执行。

| 当前发生了什么？ | i 的值是多少？ | 这一轮打印什么？ |
| --- | --- | --- |
| 首次进入循环，程序创建 i，并检查它是否小于 3。 | 0 | 程序打印 `0=2`。 |
| 循环体结束，程序给 i 加一，再检查条件。 | 1 | 程序打印 `1=4`。 |
| 程序再次给 i 加一并检查条件。 | 2 | 程序打印 `2=6`。 |
| 程序给 i 加一后发现条件为假。 | 3 | 程序离开循环，不再读取数组。 |

**改一处，先猜结果，再运行。** 把 `i < 3` 改成 `i < 2`，最后一组输出就消失了。请不要尝试改成 `i <= 3`：那样程序会去读不存在的第四格，读到什么没有任何保证。不能因为「好像也打印了一个数」就认为它是对的，第 3 章会教你用检查工具让这类错误现形。

### 不写下标，也能走完整个数组

想象三张照片已经分别算出了与查询照片的距离，依次是 5、2、4，距离越小越相似。打开 [nearest.cpp](flow/nearest.cpp)，运行 `s02_nearest`。

```cpp
float distances[]{5, 2, 4};  // 编译器根据初值个数确定数组长度。
float best = distances[0];
for (float d : distances) {
    if (d < best) {
        best = d;
    }
}
std::cout << "best=" << best << '\n';
```

预期输出是 `best=2`。

`for (float d : distances)` 是循环的另一种写法，叫**范围循环**。冒号右边是一个数组，左边是一个变量。每一轮开始时，程序把数组里的下一个值复制给 `d`，全部走完就结束。下面把两种写法放在一起比较。

| 比较项 | 下标循环 `for (int i = 0; i < 3; ++i)` | 范围循环 `for (float d : distances)` |
| --- | --- | --- |
| 循环体里能知道现在是第几个吗？ | 能，`i` 就是下标。 | 不能，只拿到值。 |
| 会不会写错边界？ | 会，`<` 写成 `<=` 就越界了。 | 不会，长度由编译器负责。 |
| 什么时候用？ | 需要下标，或者只走一部分时。 | 从头到尾每个都看一遍时，优先用它。 |

在条件判断那一行设置断点，每次暂停时观察两个变量。

| 场景 | 当前的 d | 判断前的 best | 判断后的 best |
| --- | --- | --- | --- |
| 程序读取第一张照片。 | 5 | 5 | 5 |
| 程序读取第二张照片。 | 2 | 5 | 2 |
| 程序读取第三张照片。 | 4 | 2 | 2 |

**改一处，先猜结果，再运行。** 把最后一个距离改成 1。你应该看到最后一轮才把 `best` 从 2 改成 1，输出变成 `best=1`。

单凭最后打印的距离，能知道最近的是第几张照片吗？不能，因为范围循环没有给你下标。第 4 章会把行号和距离放进同一个结构里，解决这个问题。

> 📝 **工程经验**：真实工程里范围循环远多于下标循环，因为它不可能越界。Hector 的 `src/core/snapshot_impl.cpp` 里遍历所有列时写的是 `for (auto &slot : columns_)`。这里的 `auto &` 多了一个 `&`，表示 `slot` 不是复制出来的副本，而是直接指代数组里的那一项，这样既不用复制，循环体里对 `slot` 的修改也会落到原数组上。`&` 的这个用法叫引用，第 3 章第 1 篇讲。

## 两行三列的表怎样存，怎样读？

打开 [matrix.cpp](flow/matrix.cpp)，运行 `s02_matrix`。

```cpp
int table[2][3]{{1, 2, 3}, {4, 5, 6}};
int sums[2]{};   // 每一行都有独立的总和，初值都是 0。

for (int row = 0; row < 2; ++row) {
    for (int col = 0; col < 3; ++col) {
        sums[row] += table[row][col];  // 先选择一行，再选择其中一个数。
    }
}
std::cout << sums[0] << ' ' << sums[1] << '\n';
```

预期输出是 `6 15`。

`int table[2][3]` 声明了一个两行三列的**二维数组**。读 `table[1][0]` 时从左往右：第一个下标选行，得到第二行，第二个下标在这一行里选列，得到 4。在内存里，这六个数是连续放在一起的，一行接着一行。

```text
            col 0   col 1   col 2
table[0]      1       2       3
table[1]      4       5       6

内存里的实际顺序：1  2  3  4  5  6
```

上半部分是我们脑子里的表格，下半部分是内存里的样子。第二行的第一个数 4 紧跟在第一行的最后一个数 3 后面。

循环套循环时，外层每走一步，内层要完整地走一遍。外层的 `row` 是 0 时，内层的 `col` 从 0 走到 2，`sums[0]` 从 0 依次变成 1、3、6。外层的 `row` 变成 1，内层的 `col` 重新从 0 开始，`sums[1]` 从 0 依次变成 4、9、15。

**改一处，先猜结果，再运行。** 把 6 改成 10，输出变成 `6 19`。只有第二行的和变了。

> 📝 **工程经验**：向量数据库不会用 `float table[行数][维度]` 这种写法保存向量，因为行数和维度都要到运行时才知道。它们的做法是申请一整块连续的内存，自己算位置：第 `id` 行的起点是「整块的起点加上 `id` 乘以维度」。这和上面图里「一行接着一行」的布局完全一样。Hector 的 `DenseColumn::Get`（`src/core/column_store_impl.cpp`）里那句 `chunk + static_cast<size_t>(id % kChunkRows) * dim_` 算的就是这个位置。连续存放的好处是处理器读取相邻的数据特别快。

## 循环里怎样跳过一轮，怎样提前结束？

`for` 适合「次数已知」的循环。只知道「条件成立就继续」时，用 `while`。打开 [scan.cpp](flow/scan.cpp)，运行 `s02_scan`。程序要从四行里找出前两个可见的行。

```cpp
bool visible[]{true, false, true, true};
int next{0};
int found{0};
while (next < 4) {
    int row = next++;  // row 取得自增之前的行号，next 随后已经指向下一行。
    if (!visible[row]) {
        continue;      // 回到 while 的条件判断处。
    }
    std::cout << row << ' ';
    if (++found == 2) {
        break;         // 已经找到两行，直接离开循环。
    }
}
```

预期输出是 `0 2`。

`continue` 跳过本轮余下的语句，直接回到条件判断。`break` 立刻离开整个循环。

| 本轮的 row | 下次要看的 next | 已找到的 found | 为什么继续或者停止？ |
| --- | --- | --- | --- |
| 0 | 1 | 1 | 当前行可见，程序打印 0。数量还不够，继续循环。 |
| 1 | 2 | 1 | 当前行不可见，`continue` 跳过本轮剩余语句，回到条件判断。 |
| 2 | 3 | 2 | 当前行可见，程序打印 2。找到两行后，`break` 结束整个循环。 |

**改一处，先猜结果，再运行。** 把 `++found == 2` 里的 2 改成 3。程序还会去看下标 3，输出变成 `0 2 3`。

这里有个容易写错的地方。如果把推进 `next` 的动作放在 `continue` 之后，遇到不可见的行时 `next` 就不会前进，程序会永远停在同一行，这叫死循环。

[do_while.cpp](flow/do_while.cpp) 比较了两种判断时机，运行 `s02_do_while`。

```cpp
int limit{0};
int first{0};
while (first < limit) {  // 执行前先判断条件。
    ++first;
}

int second{0};
do {
    ++second;
} while (second < limit);  // 执行后才判断，句尾有分号。
std::cout << first << ' ' << second << '\n';
```

预期输出是 `0 1`。`while` 先问该不该执行，条件一开始就是假，所以一次也不执行。`do` 后面的代码先执行一次，再问要不要重复。

**改一处，先猜结果，再运行。** 把 `limit` 改成 2。两种写法都执行两次，输出变成 `2 2`。

下一篇请读[函数](3-functions.md)。
