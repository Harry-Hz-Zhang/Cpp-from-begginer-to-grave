# 第 6 章 第 1 篇　模板：同一份代码处理不同类型

[回到本章目录](README.md)

这一篇解释第 5 章里一直在用的尖括号。读完以后，你应该能看着 `template <typename T>` 开头的声明，在纸上把 `T` 换成具体类型，写出编译器实际使用的那一份代码。

## [不用模板时，同一个函数要写几遍？](templates/three_times.cpp)

先看没有模板的日子是怎么过的。现在要给整数、单精度小数、双精度小数分别求平方。运行 `s06_three_times`。

```cpp
int square_int(int x) { return x * x; }
float square_float(float x) { return x * x; }
double square_double(double x) { return x * x; }

int main() {
    std::cout << square_int(3) << ' ' << square_float(1.5f) << ' ' << square_double(2.5) << ' ';
    double half{2.5};
    std::cout << square_int(half) << '\n';
}
```

逐行解释如下。

1. 前三行是三个函数。它们的函数体一字不差，都是 `return x * x;`，只有类型不同。
2. `main` 的第一行分别调用三个函数，打印 `9 2.25 6.25`。
3. 最后一行出了问题：`half` 是 2.5，却交给了只收整数的 `square_int`。第 2 章讲过，圆括号传参允许隐式转换，2.5 被悄悄截成 2，结果是 4。

预期输出：

```text
9 2.25 6.25 4
```

这段代码有两个毛病。第一，同样的逻辑抄了三遍，哪天要改成 `x * x * x`，就得改三处，漏掉一处就是缺陷。第二，调用的人必须自己记住哪个类型配哪个函数名，记错了编译器也不吭声，最后那个 4 就是这样来的。类型一多，这两个毛病都会成倍放大。

模板要解决的就是这件事：**函数只写一份，把类型留成空位，由编译器按每次调用的类型替你抄写。**

## [尖括号里填的是什么？](templates/square_of.cpp)

求平方时，整数和小数都可以用 `x * x`。如果只写一份函数，怎样把参数类型留给调用者决定？看 `s06_square_of` 里的这段声明。

```cpp
template<class T>
T square(T x) {
    return x * x;
}
```

第一行的 `template<class T>` 叫**模板头**，它声明下面这个函数有一个空位，名字叫 `T`。这里的 `T` 是**模板参数**，暂时代表一种类型。`class` 在这个位置表示「这里填类型」，所以连 `int` 也能填进去。函数名左边的 `T` 是返回值的类型，括号里的 `T` 是参数 `x` 的类型。

在 `square<int>(3)` 中，尖括号里的 `int` 告诉编译器要哪种函数，圆括号里的 3 才是拿来计算的数。`square(1.5)` 省略了尖括号，编译器从 1.5 推断出 `T` 是 `double`，也就是双精度浮点数。两次调用打印出 `9 2.25`。

按具体类型得到可以使用的函数，这个过程叫**模板实例化**。可以在纸上把第一份签名写成 `int square(int x)`，第二份写成 `double square(double x)`。它们和上一节手写的 `square_int`、`square_double` 是一回事，区别只在于这次是编译器替你抄的。

```text
你写的一份模板                     编译器按调用生成的函数
template<class T>                  square<int>(3)   用到  int square(int x)
T square(T x) { return x * x; }    square(1.5)      用到  double square(double x)
```

上一节那个「2.5 算出 4」的错误在这里不会发生：写 `square(half)` 时，编译器按 `half` 的类型推断出 `T` 是 `double`，没有任何转换。

**改一处，先猜结果，再运行。** 把第二次调用改成 `square<double>(1.5)`，显式写出类型后结果不变。再把它改成 `square("ab")`，这次编译失败，本机 Clang 的报错是：

```text
invalid operands to binary expression ('const char *' and 'const char *')
```

这句话的意思是「两个字符串字面量不能相乘」。它说明了模板的一条重要规则：模板本身不限制 `T` 是什么，但是把具体类型代进去以后，函数体里的每一行都必须成立。请注意报错指向的是模板内部的 `x * x`，而不是你写错的那次调用。模板的报错常常这样「指错地方」，后面讲概念时会教你怎样让报错回到调用处。

> 📝 **工程经验**：模板的定义通常要整个写在头文件或者模块接口文件里，不能像普通函数那样把函数体藏进 `.cpp`。原因是编译器要在看到 `square<int>` 的那个地方现场抄写一份，它必须看得见完整的函数体。Hector 的 `src/common/byte_stream_impl.cpp` 里有一个只在本文件内使用的 `template <typename T> absl::StatusOr<T> ReadLittleEndian(ByteReader &reader)`，它能放在 `.cpp` 里，正是因为所有用到它的地方都在同一个文件。头文件和编译单元是第 7 章的内容。

## [给整列数据指定类型，要把模板写在哪里？](templates/column.cpp)

运行 `s06_column`。表里有一个编号列和一个名字列。它们都需要在末尾添加一项，但编号是整数，名字是字符串。

```cpp
template<typename T>
struct Column {
    std::vector<T> values;
    void append(const T& value) {
        values.push_back(value);
    }
};
```

这次 `template` 放在结构体前，说明整个类型都可以留出参数，这叫**类模板**。`typename T` 在这里与 `class T` 意思相同，两种写法可以互换，真实工程里两种都会遇到。只要确定一次 T，下面两处都会跟着变化。

| 创建的对象 | 成员 values 的类型 | 添加数据时接收的形参 |
| --- | --- | --- |
| `Column<int> ids;` | `std::vector<int>` | `const int& value` |
| `Column<std::string> names;` | `std::vector<std::string>` | `const std::string& value` |

执行 `ids.append(7)` 时，函数先只读地借用这个数，再把它复制进数组。另一个对象调用 `names.append("cat")`，字符串和整数各有自己的容器。最后 `ids.values.front()` 先找到编号列里的数组，再读取第一个数。程序打印 `7 cat`。

现在可以回答第 5 章留下的问题了。`std::vector<int>` 里的 `std::vector` 就是标准库写好的一个类模板，尖括号里的 `int` 是你填给它的模板实参。`Column<int>` 和 `Column<std::string>` 是两个互不相干的类型，就像 `std::vector<int>` 不能赋值给 `std::vector<std::string>` 一样。

在 Infinity 的 `src/common/blocking_queue.cppm` 中，`template <typename T>` 同样写在类前面。读到 `Enqueue(const T& task)` 时，先假设 T 是一条具体的任务类型，再读队列如何保存这条任务。第 8 章再看队列满了以后谁需要等待。

## [创建对象时，尖括号什么时候可以不写？](templates/ctad.cpp)

调用函数模板时可以省略尖括号，让编译器从实参推断。从 C++17 开始，创建类模板的对象时也可以这样做。运行 `s06_ctad`。

```cpp
std::pair entry{7, 1.5};
std::vector ids{2, 4, 6};
std::array coordinates{1.5f, 2.5f};

std::cout << entry.second << ' ' << ids.size() << ' ' << coordinates.size() << ' ';
std::cout << std::is_same_v<decltype(ids), std::vector<int>> << '\n';
```

1. 第一行没有写 `std::pair<int, double>`，编译器根据初值 7 和 1.5 推断出这两个类型。
2. 第二行推断出 `std::vector<int>`。
3. 第三行推断出 `std::array<float, 2>`，连长度 2 也是数出来的。
4. 最后一行用 `decltype(ids)` 取出 `ids` 的类型，再用 `std::is_same_v` 问它和 `std::vector<int>` 是不是同一个类型，答案是 1。这两个工具在本篇末尾还会细讲。

预期输出：

```text
1.5 3 2 1
```

这个功能的名字很长，叫类模板实参推导，英文缩写是 CTAD。你不需要记名字，只需要在看到 `std::unique_lock lock(mutex_);` 这种「明明是模板却没写尖括号」的代码时不觉得奇怪。

**改一处，先猜结果，再运行。** 把第二行改成 `std::vector ids{2, 4.5, 6};`。这次编译失败，因为三个初值的类型不一致，编译器不知道该推断成整数还是小数，它不会替你猜。

> 📝 **工程经验**：推断只在「初值已经把类型说清楚」时才省得放心。空容器没有初值可以推断，必须写全，例如 `std::vector<int> ids;`。类的成员变量和函数的参数也都要写全类型。Hector 里省略尖括号最常见的地方是加锁，例如 `src/core/engine_impl.cpp` 中的 `std::unique_lock lock(catalog_mu_);`，锁的类型由括号里的互斥量决定，写全了反而啰嗦。加锁本身是第 8 章的内容。

## [维度能不能也写进类型里？](templates/fixed.cpp)

到目前为止，尖括号里填的都是类型。它还能填一个编译时就确定的值。请把 `template<std::size_t N>` 和刚才的 `template<class T>` 放在一起看。`std::size_t` 是常用来表示大小的无符号整数类型，所以这里要提供一个编译时就能确定的整数 `N`。这种参数叫**非类型模板参数**。

```cpp
template<std::size_t N>
struct Point {
    std::array<float, N> coordinates;
};

Point<2> a{{3, 4}};
Point<3> b{{3, 4, 5}};
```

`s06_fixed` 里的 `Point<2>` 使用 `std::array<float, 2>` 保存两个坐标，`Point<3>` 则需要三个。打印两个数组的长度会得到 `2 3`。因为维度已经写进了类型，编译器能区分这两种点，把一个二维点赋值给三维点会编译失败。

你其实早就用过这种参数：`std::array<float, 3>` 的第二个实参 3 就是一个非类型模板参数。第 2 章讲过的 `constexpr` 在这里派上了用场，凡是编译期常量都可以填进来，运行时才知道的数不行。

**改一处，先猜结果，再运行。** 在 `main` 里加两行 `int n = 2;` 和 `Point<n> c{};`。编译失败，因为 `n` 是普通变量，它的值要到运行时才确定。把第一行改成 `constexpr int n = 2;` 就能通过。

> 📝 **工程经验**：非类型参数除了填数字，还常常填 `bool`，用来在编译期选择两种做法之一。Infinity 的 HNSW 索引 `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` 第 51 行是 `template <typename VecStoreType, typename LabelType, bool OwnMem>`，最后一个参数表示索引是否自己拥有内存。这样做的原因是「要不要加锁」「内存归谁」这类选择在索引创建时就定死了，写进类型以后，编译器可以把用不到的分支整段丢掉，搜索的热路径上就少了一次判断。向量数据库的维度反而很少写进类型，因为维度是用户建表时才给出的，运行时才知道。

## [通用版本对某一种类型不合适，怎么办？](templates/specialize.cpp)

模板对所有类型一视同仁，可有时候某一种类型就是需要特殊照顾。假设要报告一个值「占多少字节」。对整数来说 `sizeof` 就是答案，对字符串来说 `sizeof` 只是那个管理对象的大小，和里面有几个字符没有关系。运行 `s06_specialize`。

```cpp
template<class T>
struct Width {
    static int bytes(const T&) { return static_cast<int>(sizeof(T)); }
};

template<>
struct Width<std::string> {
    static int bytes(const std::string& text) { return static_cast<int>(text.size()); }
};

int main() {
    std::cout << Width<int>::bytes(7) << ' ' << Width<std::string>::bytes("cat") << '\n';
}
```

1. 前四行是通用版本，任何类型都直接报告 `sizeof(T)`。`static` 成员函数在第 2 章和第 4 章讲过，它不需要对象就能调用，所以后面写成 `Width<int>::bytes(7)`。
2. `template<>` 开头的那一段叫**全特化**。尖括号是空的，表示「这里已经没有留空的参数了」。类名后面的 `<std::string>` 写明这个版本专门给哪个类型用。
3. 编译器遇到 `Width<某类型>` 时，先看有没有为这个类型准备的特化，有就用特化，没有才用通用版本。

预期输出：

```text
4 3
```

整数占 4 个字节，字符串 `cat` 有 3 个字符。

**改一处，先猜结果，再运行。** 把整段特化（从 `template<>` 到它的右花括号加分号）注释掉。程序仍然能编译，输出变成 `4 24`。24 是本机上一个 `std::string` 管理对象的大小，和字符串内容无关。这正是需要特化的原因：通用版本对字符串给出的是一个「能编译但没有意义」的答案。

> 📝 **工程经验**：读真实工程时，看到 `template <>` 后面紧跟着一个带尖括号的类名，就把它读成「上面那个通用模板对这种类型的特别版本」，然后去找同名的通用模板对照着看。Infinity 的 `src/function/aggregate/first_impl.cpp` 第 58 行有 `template <> struct FirstState<VarcharT, VarcharT>`。聚合函数 `FIRST` 对定长类型直接存一个值就行，对变长字符串却要自己保管一份字符串内容，所以单独写了一个版本。

## [怎样让哈希表直接认识自己的结构体？](templates/hash_specialize.cpp)

[第 5 章讲按键查找时](../05-standard/3-lookup.md)，为了让自己的结构体当哈希表的键，我们另写了一个哈希类，再把它填进容器的第二个模板实参。当时说过还有另一种做法，现在可以兑现了。

标准库的 `std::hash` 本身就是一个类模板，它对 `int`、`std::string` 等类型有现成的特化，对你的结构体没有。你可以亲手给它补一个全特化。运行 `s06_hash_specialize`。

```cpp
struct RowId {
    int segment;
    int offset;
    bool operator==(const RowId&) const = default;
};

template<>
struct std::hash<RowId> {
    std::size_t operator()(const RowId& id) const noexcept {
        return std::hash<int>{}(id.segment) ^ (std::hash<int>{}(id.offset) << 1);
    }
};

int main() {
    std::unordered_set<RowId> seen;
    seen.insert({2, 7});
    std::cout << seen.contains({2, 7}) << seen.contains({2, 8}) << '\n';
}
```

1. `RowId` 由段号和段内偏移组成。`operator==` 后面的 `= default` 让编译器生成逐个成员比较的相等运算，哈希表需要它来确认两个键是否真的相同。
2. `template<> struct std::hash<RowId>` 和上一节的写法一模一样，只是这次特化的是标准库里的模板。
3. `std::hash<int>{}(id.segment)` 分两步读：`std::hash<int>{}` 创建一个临时的哈希对象，后面的圆括号调用它的 `operator()`。两个成员的哈希值用按位异或 `^` 合在一起，其中一个先左移一位，避免 `{2, 7}` 和 `{7, 2}` 算出同一个数。位运算在[第 2 章的选读篇](../02-syntax/5-bits.md)讲过。
4. `std::unordered_set<RowId>` 不用再写第二个模板实参，哈希表默认去找 `std::hash<RowId>`，现在它找得到了。

预期输出：

```text
10
```

`{2, 7}` 在集合里，`{2, 8}` 不在。

**改一处，读一次报错。** 把特化整段注释掉再编译，报错里会出现下面这一句：

```text
call to implicitly-deleted default constructor of 'hasher' (aka 'std::hash<RowId>')
```

意思是「`std::hash<RowId>` 这个东西没法用」。以后在工程里看到这句话，就知道是某个类型缺了哈希特化。

> 📝 **工程经验**：两种做法怎样选？这个类型到处都要当键，就特化 `std::hash`，一劳永逸。同一个类型在不同地方需要不同的哈希算法，或者键是 `std::tuple` 这种不属于你的类型，就单独写哈希类传给容器。Infinity 两种都用了：`src/planner/column_binding.cppm` 第 38 行起用 `namespace std { template <> class hash<infinity::ColumnBinding> {...} }` 给自己的类型做特化；`src/storage/catalog/meta/meta_tree.cppm` 里的键是元组，于是单独写了 `MyHash`。下一篇会逐行带读这个 `MyHash`。

## [能不能给「一类」类型单独写一个版本？](templates/partial_specialize.cpp)

全特化只照顾一个具体类型。有时候想照顾的是一整类，比如「所有指针」或者「装任何东西的 `vector`」。运行 `s06_partial_specialize`。

```cpp
template<class T>
struct Kind {
    static const char* name() { return "value"; }
};

template<class T>
struct Kind<T*> {
    static const char* name() { return "pointer"; }
};

template<class T>
struct Kind<std::vector<T>> {
    static const char* name() { return "vector"; }
};
```

第二段和第三段叫**偏特化**。怎样和全特化区分？看模板头的尖括号：全特化是空的 `template<>`，偏特化里还留着参数。类名后面的 `<T*>` 是一个样式，表示「任何类型后面跟一个星号」；`<std::vector<T>>` 表示「装任何类型的 `vector`」。编译器会挑选匹配得最具体的那一个版本。

```text
Kind<int>                  只有通用版本能匹配              value
Kind<int*>                 匹配 T*，此时 T 是 int          pointer
Kind<std::vector<float>>   匹配 vector<T>，此时 T 是 float vector
```

预期输出：

```text
value pointer vector
```

**改一处，先猜结果，再运行。** 把 `Kind<int*>` 改成 `Kind<int**>`。输出里仍然是 `pointer`，因为「指向 `int*` 的指针」也符合 `T*` 这个样式，这时 `T` 是 `int*`。

有一条限制要记住：**只有类模板能偏特化，函数模板不能。** 函数想按类型走不同的路，用普通的函数重载，或者用后面要讲的 `if constexpr`。

> 📝 **工程经验**：偏特化在业务代码里不常亲手写，但读工程代码时经常遇到，辨认方法就是上面那一条：模板头里还有参数，类名后面又带着尖括号。Infinity 的 `src/storage/column_vector/operator/binary_operator.cppm` 第 190 行是 `template <typename Operator> class BooleanResultBinaryOperator<BooleanT, BooleanT, Operator>`，意思是「左右两列都是布尔列时，不管具体是哪种运算，都走这个版本」。布尔列在 Infinity 里按位压缩存放，逐个元素处理的通用版本对它不适用，所以要单独写。

## [为什么有时 typename 写在函数体里？](templates/member_type.cpp)

`s06_member_type` 接收两个不同类型的容器。一个是装着整数 7、9 的动态数组，另一个是装着字符 A、B 的固定长度数组。这次模板参数 `Container` 代表整个容器。怎样知道其中一个元素是什么类型？

```cpp
using Element = typename Container::value_type;
Element first = rows.front();
```

标准库为这两个容器都提供了一个叫 `value_type` 的类型名。因为 `Container` 还要由调用者决定，前面的 `typename` 明确告诉编译器，双冒号右边的这个名字代表类型。第一行给它起了短名 Element。第二行才声明变量，复制容器的第一个元素。两次调用中 Element 分别是 int 和 char，所以分两行打印 `7` 和 `A`。

试着把这两行合成 `auto first = rows.front();`。在这个例子里，输出不变。现在你可以区分两种需求了。只想得到一个变量时，编译器可以根据右边的值推断类型。还想在别的声明里反复使用这个类型时，给它起一个名字就更方便。

### [typename 什么时候不能省？](templates/dependent_name.cpp)

为什么编译器需要你提醒它「这是一个类型」？因为 `Container::value_type` 这个写法有两种可能：它可以是 `Container` 里面定义的一个类型，也可以是 `Container` 的一个静态成员变量。`Container` 是什么要到调用时才知道，编译器读模板时判断不了。像这样「含义取决于模板参数」的名字叫**依赖名**。C++ 的规定是：依赖名默认不当作类型，想让它当类型，就在前面写 `typename`。

`s06_dependent_name` 里有一处省不掉的 `typename`。

```cpp
template<class Container>
void print_first(const Container& rows) {
    typename Container::value_type first = rows.front();
    std::cout << first << ' ';
}
```

预期输出是 `7 cat`。

**改一处，读一次报错。** 删掉这一行开头的 `typename` 再编译。本机的报错是：

```text
missing 'typename' prior to dependent type name 'Container::value_type'
```

这句报错直接告诉了你修法：在依赖的类型名前面补上 `typename`。

再回到上一个例子 `member_type.cpp`，把 `using Element = typename Container::value_type;` 里的 `typename` 也删掉。这次居然编译通过，输出不变。原因是 C++20 放宽了规则：在 `using` 别名的右边这类「只可能出现类型」的位置，编译器不再要求写 `typename`。所以你在工程里会看到两种写法并存。自己写的时候不必背哪些位置能省，漏写了编译器会用上面那句话提醒你。

> 📝 **工程经验**：在模板里看到 `typename X::Y`，把它读成「X 里面那个叫 Y 的类型」就行。这种写法也可以出现在概念里，用来要求「这个类型必须有某个内嵌类型」。Infinity 的 `src/storage/knn_index/knn_hnsw/hnsw_common.cppm` 第 135 行是 `concept SplitIter = requires(Iter iter) { typename Iter::Split; };`，意思是「能填进来的迭代器类型必须自带一个名叫 `Split` 的类型」。概念在本篇稍后讲。

## [编译器什么时候能省下一次判断？](templates/dispatch.cpp)

`s06_dispatch` 中的 `count` 可以接收两种输入。给它 5，就表示数量已经是 5。给它一个装着 8 和 9 的数组，就需要用 `size()` 数出有两个元素。输出因此是 `5 2`。

```cpp
template<class T>
auto count(const T& input) {
    if constexpr (std::is_integral_v<T>) {
        return input;
    } else {
        return input.size();
    }
}
```

条件 `std::is_integral_v<T>` 问的是「这次的类型是整数类型吗」。`if constexpr` 让编译器在为这个类型生成函数时选定分支。处理整数时，它只需要保留直接返回数字的分支，另一个分支被整个丢弃，连检查都不检查。

把两次实例化的结果写出来，就是下面两个普通函数。

```cpp
int count(const int& input) { return input; }                               // T 是 int
std::size_t count(const std::vector<int>& input) { return input.size(); }   // T 是 vector<int>
```

**试着让它编译失败。** 临时把 `if constexpr` 改成普通的 `if`，再构建 `s06_dispatch`。此时两个分支都得对传入的类型成立。请在构建窗口里找第一条指向 `input.size()` 的报错。本机 Clang 编译器提示 `member reference base type 'const int' is not a structure or union`，意思是这个整数没有可供调用的 `size()` 成员。

普通的 `if` 是运行时才做的选择，所以两个分支都必须能编译。`if constexpr` 是编译时做的选择，没选中的分支不要求对这个类型成立。上一节说过函数模板不能偏特化，`if constexpr` 就是最常用的替代办法。

> 📝 **工程经验**：`if constexpr` 在数据库内核里的典型用途是「按元素类型挑选最快的实现」。Infinity 的 `src/storage/knn_index/knn_hnsw/dist_func_ip.cppm` 第 60 行起，内积距离类的构造函数写着 `if constexpr (std::is_same<DataType, float>())`，后面跟着 `else if constexpr` 判断 `i8` 和 `u8`，每种元素类型选一组对应的 SIMD 函数指针。这样写的原因是元素类型在建索引时就确定了，这个判断没有必要留到每次算距离时再做。SIMD 是让处理器一次算多个数的指令，本课不展开。

## [如何读懂模板参数的限制？](templates/constraint.cpp)

下一行的编号可以是 4，却不应该是 4.5。怎样让编译器提前发现有人传入了小数？

`s06_constraint` 在声明里写了 `template<std::integral T>`。`std::integral` 是标准库定义的一个**概念**（concept），规定类型必须满足整数类型的条件。原来写 `class` 的位置换成了概念的名字，意思从「这里填任何类型」变成了「这里只能填整数类型」。调用 `next_row(3)` 会得到 `4`。

**改一处，读一次报错。** 把调用改成 `next_row(3.5)` 再编译，在诊断中找下面两行：

```text
candidate template ignored: constraints not satisfied [with T = double]
because 'double' does not satisfy 'integral'
```

第一行说类型不符合约束，方括号里的 `double` 就是这次传进去的小数类型。第二行说明是哪一个概念没满足。和本篇开头 `square("ab")` 的报错比一比：那次报错指向模板内部的乘法，这次报错指向调用处，并且直接说出了「要求是什么、你给的是什么」。让报错变得可读，是概念最实际的好处。

### [怎样自己定义一个概念？](templates/concept_define.cpp)

标准库的概念不够用时可以自己写。`s06_concept_define` 定义了一个概念，要求类型「必须有 `size()` 成员函数」。

```cpp
template<class T>
concept Sized = requires(const T& value) {
    { value.size() } -> std::convertible_to<std::size_t>;
};

template<Sized T>
std::size_t count(const T& rows) { return rows.size(); }

template<class T>
    requires Sized<T>
bool is_empty(const T& rows) { return rows.size() == 0; }
```

1. `concept Sized = ...;` 定义一个名叫 `Sized` 的概念。等号右边是一个在编译期算出真假的条件。
2. `requires(const T& value) { ... }` 叫 **requires 表达式**。圆括号里假想有一个 `T` 类型的对象叫 `value`，花括号里列出要求。它不会真的创建对象，也不会执行任何代码，只检查这些写法能不能通过编译。
3. `{ value.size() } -> std::convertible_to<std::size_t>;` 是一条要求，分两半读。花括号里的 `value.size()` 必须是合法的调用；箭头后面进一步要求它的返回值能转换成 `std::size_t`。
4. `template<Sized T>` 是第一种用法，和上一节的 `std::integral` 用法相同。
5. `requires Sized<T>` 是第二种用法，叫 **requires 子句**，写在模板头后面，效果和第一种相同。条件比较长或者涉及多个参数时用这种写法。

`requires` 这个词在两个地方出现，含义不同：出现在模板头后面时是「下面这个模板要满足的条件」，后面带着圆括号和花括号时是「列出一组要求」。真实代码里偶尔会看到两个连写的 `requires requires (...) {...}`，前一个是子句，后一个是表达式。

预期输出：

```text
2 3 1 0
```

数组有 2 个元素，字符串 `cat` 有 3 个字符，空数组是空的，最后的 `Sized<int>` 是 0。概念本身可以当成一个编译期的布尔值使用。

**改一处，读一次报错。** 在 `main` 里加一句 `count(5);`。报错有四行，一层层往里解释：

```text
no matching function for call to 'count'
candidate template ignored: constraints not satisfied [with T = int]
because 'int' does not satisfy 'Sized'
because 'value.size()' would be invalid: member reference base type 'const int' is not a structure or union
```

从上往下读：找不到能用的 `count`；唯一的候选因为约束不满足被排除；`int` 不满足 `Sized`；具体是 `value.size()` 这条要求不成立。

> 📝 **工程经验**：概念在工程里的作用相当于「写给模板参数的接口说明」。第 4 章用虚函数规定「派生类必须实现哪些函数」，概念则在编译期规定「填进来的类型必须能做哪些事」，而且不需要继承，也没有虚函数调用的开销。Infinity 的 `src/storage/knn_index/knn_hnsw/hnsw_common.cppm` 第 36 行起定义了 `DataIteratorConcept`，要求迭代器类型有 `iter.Next()` 和 `iter.GetRowCount()`，后者写作 `{ iter.GetRowCount() } -> std::same_as<size_t>;`。HNSW 建索引时每插入一个向量都要调用这些函数，这里用概念而不用虚函数，就是为了让编译器能把调用内联掉。

## 类型萃取：在编译期向类型提问

这一节的三个例子**只要求能读懂**，第一遍不用会写。

前面已经见过 `std::is_integral_v<T>` 和 `std::is_same_v<A, B>`。它们都来自头文件 `<type_traits>`，统称**类型萃取**（type traits）。名字听上去玄，其实就是一批「在编译期回答关于类型的问题」的小模板。读法有固定规律：

| 写法 | 读作 | 结果是什么？ |
| --- | --- | --- |
| `std::is_integral_v<T>` | T 是整数类型吗？ | 编译期的 `true` 或 `false`。 |
| `std::is_same_v<A, B>` | A 和 B 是同一个类型吗？ | 编译期的 `true` 或 `false`。 |
| `std::is_trivially_copyable_v<T>` | T 可以逐字节复制吗？ | 编译期的 `true` 或 `false`。 |
| `std::decay_t<T>` | 去掉 T 的引用和只读限定以后是什么类型？ | 一个类型。 |

名字以 `_v` 结尾的给出一个值（value），以 `_t` 结尾的给出一个类型（type）。老代码里会看到不带后缀的 `std::is_integral<T>::value` 和 `std::decay<T>::type`，它们是同一个东西的旧写法。

### [只读引用里面装的是哪种值？](templates/decay.cpp)

在 `s06_decay` 里，`int row{7}` 明确写出了整数类型，但下一行的 `const auto& cell = row` 没有写 `int`。怎样让编译器告诉我们 `cell` 究竟是什么类型？

`decltype(cell)` 读出这个变量的声明类型 `const int&`。对这个整数引用使用 `std::decay_t` 后，去掉引用和只读限定，就得到 `int`。代码用 `std::is_same_v` 逐一核对这两个答案，所以打印出 `1 1`。把 `const auto& cell` 改成 `auto cell`，两次比较会变成 `0 1`。

为什么需要「去掉引用和只读」？因为在类型系统里，`int`、`const int`、`int&`、`const int&` 是四个不同的类型。想问「这归根到底是不是一个 `int`」时，要先把这些修饰剥掉再比较。

Hector 的 `src/core/filter_impl.cpp` 在 `Compare` 中用只读引用 `c` 接收单元格里的值。接下来要用 `std::get<T>(value)` 从比较对象里取出同类型的值，所以它用 `std::decay_t<decltype(c)>` 求出实际存储的类型。`std::get` 在[第 3 篇](3-values.md)讲。

### [怎样让编译器替我检查「这个类型能不能整块写进文件」？](templates/static_check.cpp)

[第 5 章讲二进制文件时](../05-standard/5-files.md)说过，只有不含指针的简单结构体才能整块写进文件。靠人记住这条规则不可靠，可以让编译器来把关。运行 `s06_static_check`。

```cpp
struct Header {
    std::uint32_t magic;
    std::uint32_t rows;
};
static_assert(sizeof(Header) == 8, "Header must be exactly 8 bytes");

template<class T>
std::size_t byte_size(const T&) {
    static_assert(std::is_trivially_copyable_v<T>, "T must be plain bytes");
    return sizeof(T);
}
```

`static_assert(条件, "说明文字")` 是**静态断言**。条件在编译期计算，不成立时编译失败并显示后面的文字。它不产生任何运行时的代码。第一处断言锁定了文件头的大小，第二处断言要求填进来的类型可以逐字节复制。预期输出是 `8 0`，后面的 0 表示 `std::string` 不能逐字节复制，因为它内部有指向堆内存的指针。

**改一处，读两次报错。** 先在 `Header` 里加一个成员 `std::uint8_t flag;`，编译报错：

```text
static assertion failed due to requirement 'sizeof(Header) == 8': Header must be exactly 8 bytes
expression evaluates to '12 == 8'
```

只加了 1 个字节，大小却从 8 变成了 12，多出来的 3 个字节是编译器为了对齐而填充的空位，[第 3 章第 5 篇](../03-memory/5-advanced.md)讲过对齐。撤销这处修改，再在 `main` 里加一句 `byte_size(std::string{});`，报错变成：

```text
static assertion failed due to requirement 'std::is_trivially_copyable_v<std::string>': T must be plain bytes
```

> 📝 **工程经验**：凡是「改了这个结构体，磁盘上的旧文件就读不出来」的地方，都值得放一条 `static_assert`。原因是这类错误在运行时极难发现：程序不会崩溃，只是读出一堆错位的数据。把检查放在编译期，有人往结构体里加成员的那一刻就会被拦住。Infinity 的 `src/parser/type/serialize.h` 第 30 行在序列化函数里写了 `static_assert(std::is_standard_layout_v<T>, "T must be POD");`，同一个文件第 25 行还把这个要求定义成了概念 `POD`。

### [C++20 之前的代码怎样限制模板参数？](templates/enable_if.cpp)

概念是 C++20 才有的。在那之前，人们用一种拐弯抹角的写法达到同样的目的，老代码和第三方库里至今很多。你只需要认得它。运行 `s06_enable_if`。

```cpp
template<class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
T next_old(T id) { return id + 1; }

template<std::integral T>
T next_new(T id) { return id + 1; }
```

两个函数的意思完全相同：只接受整数类型。上面是旧写法，下面是新写法。

旧写法的读法是把 `std::enable_if_t<条件, int> = 0` 整个当成一句「要求条件成立」。它的原理是：条件为真时，`std::enable_if_t<条件, int>` 就是 `int`，这个位置成了一个带默认值 0 的非类型模板参数，没有任何实际作用；条件为假时，`std::enable_if_t` 根本不存在，这个模板「代入失败」。C++ 规定模板代入失败不算错误，编译器只是把它从候选里悄悄划掉。这条规则的英文缩写是 SFINAE，你在资料里会遇到这个词。

预期输出是 `10 4 4`。前两个数字是 `is_integral_v<int>` 和 `is_integral_v<double>`，后两个是两种写法各自算出的 4。

**改一处，比较两种报错。** 分别调用 `next_old(3.5)` 和 `next_new(3.5)`，本机的报错是：

```text
candidate template ignored: requirement 'std::is_integral_v<double>' was not satisfied [with T = double]
candidate template ignored: constraints not satisfied [with T = double]
```

如今的 Clang 对两种写法都能给出清楚的提示，但是声明本身的可读性差得很远。自己写新代码时一律用概念。

> 📝 **工程经验**：判断一份代码该用哪种写法，看项目的 C++ 标准。Hector 和 Infinity 都用 C++20 以上的标准，约束基本都写成概念；在 Infinity 的 `src` 目录里搜索 `enable_if`，只有两处，其中一处在 `src/storage/invertedindex/common/external_sort_merger.cppm` 第 157 行，用的还是更老的 `typename std::enable_if<std::is_scalar<KeyType>::value>::type`。遇到它，按上面的办法读成「要求 `KeyType` 是标量类型」就可以继续往下读了。

## 这一篇讲了什么？

读模板代码的办法只有一个：**把模板参数换成具体类型，写出编译器实际使用的那份代码。**

| 看到的写法 | 读作 |
| --- | --- |
| `template<class T>` 或 `template<typename T>` | 下面的函数或类有一个类型空位，叫 T。 |
| `template<std::size_t N>` | 空位里填一个编译期的整数。 |
| `template<>` 加上 `类名<具体类型>` | 全特化：通用模板对这一种类型的特别版本。 |
| `template<class T>` 加上 `类名<T*>` | 偏特化：对一类类型的特别版本。 |
| `typename X::Y` | X 里面那个叫 Y 的类型。 |
| `if constexpr (条件)` | 编译期选分支，没选中的分支不要求能编译。 |
| `template<std::integral T>`、`requires ...` | 对空位能填什么提出要求。 |
| `std::is_xxx_v<T>`、`std::xxx_t<T>` | 在编译期向类型提问，得到一个值或一个类型。 |
| `static_assert(条件, "文字")` | 条件不成立就编译失败。 |

下一篇请读[把操作交给别的代码，以及参数包](2-advanced.md)。
