# 第 4 章第 1 篇　把数据和操作放在一起

[回到本章目录](README.md)

## 类、对象、成员到底对应哪几行？

把 [hit.cpp](data/hit.cpp) 中的 `Hit` 读成「某一次搜索找到的一行」。**类**是一份说明书，写明每一份结果需要保存哪些数据。程序运行后按这份说明书实际造出来的某一份结果叫**对象**。**成员**是对象里面那些有名字的数据，写在类里面的函数叫**成员函数**。

| 代码 | 用自己的话怎么读？ |
| --- | --- |
| `struct Hit { ... };` | 这里定义一个名叫 Hit 的类型。右花括号后的分号结束这次类型定义。 |
| `int row;` | 每一份 Hit 都有自己的行号。 |
| `float distance;` | 每一份 Hit 也有自己的距离。 |
| `Hit search()` | 这是一个函数，它不接收参数，返回一份 Hit。 |
| `Hit{.row = 7, .distance = 4}` | 这里明确写出每个初值给哪个成员，书写顺序要与成员声明顺序一致。 |
| `Hit result = search();` | 调用函数，用它返回的结果初始化名叫 result 的对象。 |

`Hit{.row = 7, .distance = 4}` 这种带成员名的写法是 C++20 才加入的。C++ 每隔三年发布一个新版本，用年份的后两位命名，本课程统一使用 2020 年定稿的 C++20，根目录的 `CMakeLists.txt` 里 `set(CMAKE_CXX_STANDARD 20)` 就是在告诉编译器这一点。

> 📝 **工程经验**：Hector 里真正的搜索结果和这个练习几乎一样。`src/common/types.cppm` 里的 `struct Hit` 只有 `RowId row_id;` 和 `float distance;` 两个成员，上方的注释说明「distance 越小越好」。把一起出现、一起传递的几个数据捆成一个有名字的类型，函数的参数和返回值就不会变成一长串容易写反顺序的 `int` 和 `float`。

### 对象名后写点号，指针后写什么？

在 [member_pointer.cpp](data/member_pointer.cpp) 中，`Hit* p = &hit;` 只增加一个指针，手里的结果对象仍然只有一个。

```cpp
Hit hit{7};
Hit* p = &hit;
std::cout << hit.row << ' ';
p->row = 8;       // 先找到 p 指向的对象，再修改它的 row。
std::cout << (*p).row << ' ' << hit.row << '\n';
```

如果手里拿的是对象本身，用点号访问成员，写 `hit.row`。如果手里拿的是指针，用箭头，写 `p->row`。箭头是 `(*p).row` 的简写，意思是先按地址找到对象，再取它的成员。通过 `p->row` 写入 8，再读 `(*p).row` 和 `hit.row`，两处都是 8，输出是 `7 8 8`。

圆括号不能省。点号的优先级高于星号，若写 `*p.row`，编译器会先尝试在指针 `p` 上找成员 `row`，而指针没有成员。

**改一处：** 把 `p->row = 8;` 改成 `(*p).row = 8;`，输出不变。以后看源码时，先弄清点号或箭头左侧是对象、引用还是指针。上一章的智能指针也用箭头，`owner->id` 的读法与这里相同。

## 同一个对象，为什么会多占三个字节？

在 [layout.cpp](data/layout.cpp) 中，记录头的第一个字段是单字节标记，第二个字段是占四字节的行数。

```cpp
struct Header {
    char tag;
    std::uint32_t rows;
};
// offsetof 给出从对象起点到指定成员之间的字节数。
std::cout << "offset=" << offsetof(Header, rows);
std::cout << " alignment=" << alignof(Header);
std::cout << " bytes=" << sizeof(Header) << '\n';
```

一个字节加四个字节是五个字节，但本机实测输出是 `offset=4 alignment=4 bytes=8`，整个对象占了八个字节。

```text
一个 Header 对象在内存里的样子（数字是从对象起点数起的字节编号）

    0      1      2      3      4      5      6      7
  ┌──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
  │ tag  │ 填充 │ 填充 │ 填充 │          rows             │
  └──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
```

第 0 个字节放字符标记 `tag`。第 1、2、3 个字节是编译器留出的空位，叫**填充**，里面不放任何成员。第 4 到第 7 个字节放 32 位整数 `rows`。

留空位的原因是**对齐**：处理器读写一个四字节整数时，要求它的起始地址是 4 的倍数。`rows` 不能从第 1 个字节开始，只能往后挪到第 4 个字节。`alignof(Header)` 打印的 4 表示整个结构体也要按 4 字节对齐。

**改一处，先猜再运行：** 把两个字段的顺序调换一下，让 `rows` 在前、`tag` 在后。本机这时 `rows` 的偏移量变成 0，整个对象仍占 8 字节，原来中间的填充现在出现在尾部。对象大小必须是对齐倍数的整数倍，这样把许多 `Header` 排成数组时，每一个的 `rows` 才都落在 4 的倍数上。

因为有填充，不能把结构体的内存原样写进文件当作文件格式，第 9 章讲存储时会回到这个问题。

### 选读：让两个成员共用同一段空间

这一小节第一遍可以跳过。[union_value.cpp](data/union_value.cpp) 把两个成员放进联合体 `union`。结构体的成员各占各的位置，联合体的成员则全部从同一个位置开始，共用一段空间，同一时刻只有一个成员有效。刚创建对象时，有效成员是行号 7。随后向距离成员写入 1.5，此时就不要再把行号当成有效成员读取。

> 📝 **工程经验**：Infinity 的行号 `RowID`（`src/parser/type/complex/row_id.h`）就是一个联合体的用法：一个 64 位整数 `value_`，和一个由 `segment_offset_`、`segment_id_` 两个 32 位整数组成的结构体，共用同一段 8 字节的空间。这样做是为了让同一个行号既能当作一个整数直接比较大小，又能拆成「第几段、段内第几行」两部分来用，而不需要在两种形式之间来回换算。严格按语言标准，写入联合体的一个成员以后再读另一个成员是没有保证的，Infinity 这里依靠的是它所用的编译器对这种写法的支持。第 2 章的 [pack.cpp](../02-syntax/bits/pack.cpp) 用移位做过同样的事。

## 有了 struct，为什么还会看到 class？

这两个关键字都可以定义带有数据和函数的类型，区别只有一个：`struct` 的成员默认公开，`class` 的成员默认私有。前面的 `Hit` 用来表达一条结果，谁都可以直接读写它的成员。如果希望使用者只能通过规定的函数读写内部数据，就把数据放到 `private` 下面，把供外面调用的函数放到 `public` 下面。这种把内部数据藏起来的做法叫**封装**。

为什么要藏？设想一个表示查询的类里有一个成员 `limit_`，表示最多返回几条结果，它必须大于 0。如果谁都能直接写 `query.limit_ = -5`，这个约束就守不住。藏起来以后，外面只能通过类提供的函数来改，函数里可以检查。

### 构造函数：对象创建时谁给成员赋初值？

读 [constructor.cpp](data/constructor.cpp)。

```cpp
class Query {
public:
    // 构造函数与类同名，没有返回类型。冒号后面的列表用传入的值初始化成员。
    explicit Query(int limit) : limit_(limit) {}

    // 后面的 const 表示这个成员函数不会通过当前对象修改普通数据成员。
    int limit() const { return limit_; }

private:
    int limit_;  // 外部不能直接访问这个成员。
};

int main() {
    Query a{3};
    const Query b{5};
    std::cout << a.limit() << ' ' << b.limit() << '\n';
}
```

上一章已经见过构造函数：它是对象创建时自动执行的函数，名字和类名相同，没有返回类型。`Query a{3};` 这一句就创建了对象，花括号里的 3 交给构造函数的参数 `limit`。这里不需要像 Java 那样写 `new`，对象直接放在栈上。

构造函数的圆括号和花括号之间有一段 `: limit_(limit)`，它叫**成员初始化列表**，意思是「用参数 `limit` 初始化成员 `limit_`」。它在函数体的花括号开始之前执行。成员名末尾的下划线只是一种命名习惯，方便区分成员和参数。若有多个成员，初始化按它们在类中声明的顺序进行，与列表里书写的顺序无关。

为什么不在函数体里写 `limit_ = limit;`？对 `int` 来说两种写法结果一样。但是有些成员只能初始化、不能赋值，例如引用成员和 `const` 成员，它们只能写在初始化列表里。所以习惯上一律使用初始化列表。

`explicit` 要求调用者明确表达构造意图。这里可以写 `Query a{3};`，如果写成 `Query a = 3;`，编译器会拒绝，因为它不允许把一个整数悄悄地当成一个 `Query`。只有一个参数的构造函数通常都加 `explicit`。

### 我没传参数，为什么有的类能创建，有的类却不能？

在 [constructor.cpp](data/constructor.cpp) 中，类已经声明了要接收一个整数的构造函数，编译器就不会再自动提供一个无参数的版本。

**改一处：** 把 `Query a{3};` 改成 `Query a{};`，编译器会报告找不到匹配的构造函数。另外留意 `Query a();` 是一个名叫 a、返回 Query 的函数声明，和创建对象的 `Query a{};` 意思完全不同，这是 C++ 的一个著名陷阱，用花括号可以避开它。

打开 [default_constructor.cpp](data/default_constructor.cpp)。

```cpp
class Query {
public:
    Query() = default;    // 让编译器生成无参构造函数。
    explicit Query(int n) : limit_(n) {}
    int limit() const { return limit_; }

private:
    int limit_{10};       // 构造函数没给这个成员单独指定初值时用 10。
};
```

`Query() = default;` 要求编译器按默认规则生成无参构造函数。成员声明处的 `{10}` 是**默认成员初值**：哪个构造函数没有在初始化列表里提到 `limit_`，它就用 10。所以 `Query a{};` 得到 10，`Query b{3};` 的初始化列表写了 `limit_(n)`，得到 3，输出是 `10 3`。

**改一处：** 把类内的 10 改成 12，只有 a 的结果变化，输出为 `12 3`。

[delegate.cpp](data/delegate.cpp) 把同一个行位置的两种创建方法放在一起。

```cpp
Position(int s, int i) : segment(s), offset(i) {}
explicit Position(int i) : Position(0, i) {}   // 没传段号时，交给上面的构造函数补上 0。
```

使用 `Position row{5};` 时，先选中只接收偏移量的版本。它的初始化列表里写的不是成员名，而是类名 `Position(0, i)`，意思是把初始化工作交给另一个构造函数去做。这种做法叫**委托构造**，好处是初始化的步骤只写一遍。

**改一处：** 把入口改成 `Position row{2, 5};`，这次直接调用两参数版本，输出为 `2 5`。

## 成员函数怎样知道正在修改哪个对象？

看 [method.cpp](data/method.cpp)。

```cpp
class Index {
public:
    void add();  // 类里只写声明，定义放在类外。
    int size() const { return rows_; }

private:
    int rows_{0};
};

// Index:: 指明 add 属于哪个类。this 是指向当前对象的指针。
void Index::add() {
    ++this->rows_;  // 这里也可以直接写 ++rows_。
}
```

`add` 的函数体只写了一份，但 `a.add()` 改的是 `a` 的 `rows_`，`b.add()` 改的是 `b` 的 `rows_`。它靠的是一个看不见的参数：每次调用成员函数时，编译器都会把「点号左边那个对象的地址」悄悄传进去，在函数里这个地址的名字叫 `this`。`this->rows_` 就是「当前对象的 `rows_`」。直接写 `rows_` 时，编译器会自动补上 `this->`。

在 `++this->rows_;` 处设置断点调试。前三次暂停时，观察变量窗口里 `this` 的值：前两次调用来自同一个对象，地址相同；第三次的地址变了。

| 代码执行到哪里？ | this 指向谁？ | a 的 rows_ | b 的 rows_ |
| --- | --- | --- | --- |
| 两个对象刚创建。 | 此时还没有调用 add。 | 0 | 0 |
| 第一次 `a.add();` 执行完毕。 | 这次调用使用 a。 | 1 | 0 |
| 第二次 `a.add();` 执行完毕。 | 这次调用仍然使用 a。 | 2 | 0 |
| `b.add();` 执行完毕。 | 这次调用使用 b。 | 2 | 1 |

类里写着 `void add();`，它只是**声明**：告诉编译器有这样一个函数，叫什么、要什么参数、返回什么。函数体写在类的外面，叫**定义**。类外写 `void Index::add()` 时，双冒号前面的 `Index` 说明这个定义属于 Index 类。如果直接写 `void add()`，定义的就是另一个与 Index 无关的普通函数，那里没有 `this`，也不认识 `rows_`。本篇最后一节会把声明和定义分到两个文件里。

在 [this_ref.cpp](data/this_ref.cpp) 里，成员函数返回了当前对象自己。

```cpp
Count& add(int n) {
    rows_ += n;
    return *this;    // this 是当前对象的地址，*this 就是当前对象。
}
```

`Count&` 是返回类型，意味着调用方拿到的是一个已有对象的引用，而不是副本。`count.add(2)` 先把总数改为 2，返回的仍是 `count` 这个对象，所以紧接着的 `.add(3)` 就把同一份总数改成 5。最后的 `&result == &count` 比较地址，得到 1，输出是 `5 1`。

**改一处：** 只把主函数里的 `Count& result` 改成 `Count result`。已经完成的两次相加不变，但你创建了一份独立副本，最后的地址比较会得到 0。

### static 成员为什么能用类名调用？

看 [static_member.cpp](data/static_member.cpp)。

```cpp
class Page {
public:
    Page() : id_(++created_) {}
    int id() const { return id_; }
    static int created() { return created_; }  // 静态成员函数不需要传入某个对象。

private:
    inline static int created_{0};  // 本例的两个对象共用这一个计数器。
    int id_;                        // 每个对象各存自己的编号。
};
```

把 `id_` 想成每份数据页自己的编号，把 `created_` 想成「一共发到了第几个编号」。普通成员每个对象各有一份，带 `static` 的成员整个类只有一份，不放在任何对象里面。第一个对象创建时，计数先加到 1，编号得到 1。第二个对象创建时，同一个计数加到 2，第二个对象拿到 2，输出是 `1 2 2`。

`Page::created()` 是静态成员函数。调用它时不需要某个对象，所以它没有 `this`，可以读 `created_`，却不能读 `id_`，因为没有人告诉它要读哪一页的编号。声明里的 `inline` 允许直接在类里面给这个静态数据一个初值，第 7 章讲头文件时会解释原因。

**改一处：** 在两个对象后面再写 `Page third;`，输出会变成 `1 2 3`。

> 📝 **工程经验**：静态成员函数最常见的用途是「换一种方式创建对象」，并且给这种方式起一个看得懂的名字。Hector 的 `RowFilter`（`src/common/common.cppm`）有一个 `static RowFilter AllowAll(RowId row_count);`，调用时写 `RowFilter::AllowAll(n)`，意思一目了然：创建一个放行全部行的过滤器。如果只靠构造函数，调用方就得写一串含义不明的空指针参数。

### 同一句话里的两个 const 分别修饰谁？

读 [const_method.cpp](data/const_method.cpp) 里的两个同名函数。

```cpp
int& value() { return number_; }             // 普通对象可以借出可写引用。
const int& value() const { return number_; } // 只读对象只能借出只读引用。
```

第二个函数里有两个 `const`。开头的 `const int&` 限制返回的引用，调用者只能通过它读取整数。右括号后面的 `const` 限制这个成员函数本身，它承诺不修改当前对象，这样的函数叫**只读成员函数**。只读对象和只读引用只能调用只读成员函数。

当程序通过只读引用 `reader` 调用 `value()` 时，编译器只能选第二个版本，读到 7。通过普通对象 `cell` 调用时，编译器选第一个版本，它返回可写引用，所以函数调用可以放在赋值号左边，`cell.value() = 9;` 直接改到了成员。再用 `reader` 读一次，看到的也是 9，输出是 `7 9`。

**改一处：** 把 `cell.value() = 9;` 改成 `reader.value() = 9;`，编译器会因为不能给只读结果赋值而报错。

[mutable_member.cpp](data/mutable_member.cpp) 展示了一个例外。只读成员函数原则上不能改任何成员，但有些成员与对象「对外表现的值」无关，例如一个统计被读了几次的计数器。给这种成员加上 `mutable`，只读成员函数就可以修改它。两次读取都返回 7，次数从 0 增加到 2，输出是 `7 7 2`。

> 📝 **工程经验**：`mutable` 在真实工程里最常见的搭档是锁。Hector 的 `FlatIndex`（`src/index/index.cppm`）把保护索引的锁声明成 `mutable std::shared_mutex mu_;`。原因是搜索函数 `Search` 不改变索引的内容，理应是只读成员函数；但多个线程同时访问时，搜索也必须先上锁，而上锁会修改锁对象本身。把锁标成 `mutable`，`Search` 才能既保持只读的承诺，又能操作锁。第 8 章会解释多个线程为什么需要这把锁。

### 谁可以访问私有成员？

在 [friend_access.cpp](data/friend_access.cpp) 里，`Buffer` 主动声明 `friend class Handle;`，意思是「我允许 `Handle` 的成员函数访问我的私有成员」。被这样指定的类叫**友元**。

**改一处：** 注释掉 `friend class Handle;` 这一行，`Handle::read` 里读取 `buffer.row_` 就会因为访问权限不足而无法编译。

恢复这行后，`main` 仍然不能直接访问 `row_`。友元权限只授予被点名的类或函数，而且是由被访问的一方主动给出的。

> 📝 **工程经验**：友元用来表达「这两个类是一起设计的，别人不要碰」。Infinity 的 `BufferObj`（`src/storage/buffer/buffer_obj.cppm`）里有一行 `friend class BufferHandle;`，上方的注释说明了目的：把「卸载」接口封起来，并且让句柄可以增加引用计数。它旁边的 `LoadInner` 和 `UnloadInner` 都是私有函数，只有 `BufferHandle` 能调用。这样一来，「使用计数加一」和「使用计数减一」只可能发生在句柄的构造和析构里，别的代码想写错都写不了。第 2 篇末尾读 `BufferHandle` 时会用到这一点。

## 让自己的类型也能用 == 和 < 比较

两个 `int` 可以直接写 `a == b`、`a < b`。自己定义的类型默认不行，编译器不知道「两个行号相等」是什么意思。C++ 允许我们为自己的类型定义这些运算符的含义，这叫**运算符重载**。写法是定义一个名字很特别的函数：`operator` 后面跟上运算符。

先看判等。[comparison.cpp](data/comparison.cpp) 的行号由段号和段内偏移量两部分组成。

```cpp
struct RowId {
    int segment;  // 数据段的编号。
    int offset;   // 这行数据在段内的位置。

    // C++20 可以让编译器按成员逐项判等。右侧参数通过只读引用传入。
    bool operator==(const RowId& other) const = default;
};
```

写 `a == b` 时，编译器把它翻译成 `a.operator==(b)`：左边的对象是调用者，右边的对象是参数。这里的 `= default` 让编译器自动生成函数体，规则是按声明顺序逐个比较成员，全部相等才算相等。a 和 b 的段号、偏移量都一致，结果为真。c 的偏移量也为 7，但段号是 3，因此 a 和 c 不相等，输出是 `1 0`。

**改一处：** 把 c 的段号也改成 2，输出变成 `1 1`。

再看比大小。「哪个行号更小」没有唯一的答案，规则要自己写。打开 [less_than.cpp](data/less_than.cpp)。

```cpp
struct RowId {
    int segment;
    int offset;

    // 写 a < b 时，编译器会调用 a.operator<(b)。函数体里的规则完全由我们决定。
    bool operator<(const RowId& other) const {
        if (segment != other.segment) return segment < other.segment;   // 先比段号。
        return offset < other.offset;                                   // 段号相同再比偏移量。
    }
};

int main() {
    RowId a{2, 7};
    RowId b{3, 1};
    std::cout << (a < b) << ' ' << (b < a) << ' ' << (a < a) << '\n';
}
```

函数体里直接写的 `segment` 是当前对象（小于号左边那个）的成员，`other.segment` 是右边那个对象的成员。规则是先比段号，段号相同再比偏移量。a 的段号 2 小于 b 的段号 3，所以 `a < b` 为真，不用再看偏移量。输出是 `1 0 0`，最后一个 0 说明一个行号不小于它自己。

**改一处，先猜再运行：** 把 b 改成 `RowId b{2, 1};`。现在段号相同，要比偏移量，7 不小于 1，输出变成 `0 1 0`。

定义了 `operator<` 以后，标准库就知道怎样给一组 `RowId` 排序了，第 5 章的排序算法和有序容器都靠它。

> 📝 **工程经验**：Infinity 的 `RowID`（`src/parser/type/complex/row_id.h`）手写了 `<`、`<=`、`==`、`!=`、`>`、`>=` 一整组比较运算符，每个函数体只有一行，比较的都是把段号和偏移量拼在一起的那个 64 位整数 `value_`。数据库里行号要频繁地排序、去重、当作查找的键，把比较规则写在类型自己身上，所有用到它的容器和算法就都遵守同一套规则。Hector 选了另一种写法：`src/common/types.cppm` 里的 `bool HitLess(const Hit &a, const Hit &b);` 是一个普通函数而不是运算符，上方的注释写明了规则：距离升序，距离相同时按行号升序。「距离小的排前面」只是 `Hit` 的一种排法，给它起一个明确的名字，读代码的人就不会误以为小于号还有别的含义。

## 把一个类拆成头文件和源文件

到目前为止，每个示例都把类的全部内容写在一个 `.cpp` 文件里。真实工程不这样做。一个类往往被几十个源文件使用，不可能在每个文件里都抄一遍它的全部代码。

回忆 [method.cpp](data/method.cpp)：类里面只写 `void add();` 这个声明，函数体写在类的外面。既然能分开写，就能分到两个文件里。

- **头文件**（扩展名 `.h`）放类的定义：有哪些成员，有哪些成员函数的声明。它回答「这个类长什么样、能做什么」。
- **源文件**（扩展名 `.cpp`）放成员函数的定义。它回答「这些函数具体怎么做」。

其他文件想使用这个类，只需要用 `#include` 把头文件包含进来。打开 [data/split/](data/split/main.cpp) 目录，这里有三个文件。

[counter.h](data/split/counter.h) 是头文件。

```cpp
#pragma once   // 包含保护：同一个源文件里即使多次包含本文件，内容也只展开一次。

class Counter {
public:
    void add();        // 这里只有声明：函数叫什么、要什么参数、返回什么。
    int size() const;

private:
    int rows_{0};      // 数据成员必须写在这里，因为使用者要靠它知道一个 Counter 占多大。
};
```

[counter.cpp](data/split/counter.cpp) 是实现它的源文件。

```cpp
#include "counter.h"

// 函数名前面的 Counter:: 说明这是 Counter 类的成员函数。
void Counter::add() { ++rows_; }

int Counter::size() const { return rows_; }
```

[main.cpp](data/split/main.cpp) 使用这个类。

```cpp
#include "counter.h"   // 只包含头文件。add 的函数体在 counter.cpp 里，由链接器接上。

int main() {
    Counter rows;
    rows.add();
    rows.add();
    std::cout << rows.size() << '\n';
}
```

运行 `s04_split`，输出是 `2`。下面的图说明三个文件怎样变成一个程序。

```text
  counter.h ──（被包含）──▶ main.cpp    ──编译──▶ main 的目标文件    ─┐
      │                                                              ├─链接─▶ s04_split
      └─────（被包含）──▶ counter.cpp ──编译──▶ counter 的目标文件 ─┘
```

`#include "counter.h"` 的效果是把头文件的全部文字原样粘贴到这一行。编译器分别编译两个源文件，各得到一个中间产物，叫目标文件。编译 `main.cpp` 时，编译器从粘贴进来的类定义里知道 `Counter` 有 `add` 和 `size`，但找不到它们的函数体，于是先记下「这里需要 `Counter::add`」。最后一步叫**链接**，链接器把两个目标文件拼在一起，把 `main` 里的调用和 `counter.cpp` 里的函数体接上。第 7 章会完整讲编译和链接。

这个目标在 [CMakeLists.txt](CMakeLists.txt) 里的登记方式也相应地变了：`add_executable(s04_split data/split/main.cpp data/split/counter.cpp)` 列出了两个源文件。头文件不用列，它是被包含进去的。

这里有三处写法值得停下来问为什么。

**为什么函数名前面要写 `Counter::`？** 源文件里的函数已经不在类的花括号里面了，编译器需要知道 `add` 是谁的成员。

**改一处：** 把 `counter.cpp` 里的 `void Counter::add()` 改成 `void add()`。本机编译器报错 `error: use of undeclared identifier 'rows_'`。没有了 `Counter::`，这就是一个普通函数，它没有 `this`，自然不认识 `rows_`。

**为什么头文件第一行要写 `#pragma once`？** 这一行叫**包含保护**。头文件经常被间接地包含多次，例如 `a.h` 包含了 `counter.h`，`main.cpp` 又同时包含 `a.h` 和 `counter.h`，这时 `Counter` 的定义就会在 `main.cpp` 里被粘贴两遍，而同一个类在一个源文件里只允许定义一次。

**改一处：** 删掉 `counter.h` 里的 `#pragma once`，再把 `main.cpp` 里 `#include "counter.h"` 那一行复制一遍，让它出现两次。本机编译器报错 `error: redefinition of 'Counter'`。把 `#pragma once` 加回去，即使包含两次也能通过。你在别的代码里还会看到另一种等价的老写法，由 `#ifndef`、`#define`、`#endif` 三行组成，作用相同。

**为什么数据成员 `rows_` 是私有的，却还要写在头文件里？** 因为 `main.cpp` 里的 `Counter rows;` 要在栈上给对象留空间，编译器必须知道一个 `Counter` 占多少字节，这只能从数据成员算出来。

**再试一处：** 如果只编译 `main.cpp`、忘了 `counter.cpp`，会怎样？在工程根目录执行 `clang++ -std=c++20 04-classes/data/split/main.cpp -o /tmp/split_only`。本机报错的关键几行如下。

```text
Undefined symbols for architecture arm64:
  "Counter::add()", referenced from:
      _main in main-91ec60.o
  "Counter::size() const", referenced from:
      _main in main-91ec60.o
ld: symbol(s) not found for architecture arm64
```

这不是编译错误，而是链接错误，开头的 `ld` 就是链接器的名字。它说 `main` 里用到了 `Counter::add()`，但是找遍所有目标文件都没有它的函数体。以后看到 `Undefined symbols`，第一反应应该是「有一个源文件没有加进构建目标」。`main-91ec60.o` 里的那串字符是临时文件名，每次不同。

> 📝 **工程经验**：拆成两个文件最实际的好处是省编译时间。修改 `counter.cpp` 里的函数体，只需要重新编译这一个文件再链接；而修改头文件，所有包含它的源文件都要重新编译。所以大工程的头文件写得尽量少、尽量稳定。Hector 和 Infinity 用的是 C++20 的模块，文件扩展名不同，思路完全一样：Infinity 的 `src/storage/buffer/buffer_handle.cppm` 相当于头文件，里面的 `BufferHandle` 只有成员函数的声明；`src/storage/buffer/buffer_handle_impl.cpp` 相当于源文件，里面每个函数都以 `BufferHandle::` 开头。Hector 的 `src/index/index.cppm` 和 `src/index/flat_index_impl.cpp` 也是同样的一对。第 7 章会讲模块。

下一篇：[对象的一生：构造、拷贝、移动和析构](2-lifetime.md)

