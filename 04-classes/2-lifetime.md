# 第 4 章第 2 篇　对象的一生：构造、拷贝、移动和析构

[回到本章目录](README.md)

这一篇是本章的重点，也是读懂 Infinity 的 `BufferHandle` 之前必须走完的一段路。路线是这样的：先复习析构函数，再让一个类自己管理一块内存，然后看它在被复制时怎样出错、怎样修好，最后学习比复制更省的移动。

## 对象什么时候自动清理？

上一章借用过析构函数，这里正式讲一遍。看 [destructor.cpp](lifetime/destructor.cpp)。

```cpp
class Page {
public:
    explicit Page(int id) : id_(id) { std::cout << "open" << id_ << ' '; }

    // ~ 加类名就是析构函数。这里用一条输出代替真正的资源释放。
    ~Page() { std::cout << "close" << id_ << ' '; }

private:
    int id_;
};

int main() {
    {
        Page first{1};
        Page second{2};
    }  // 先构造的 first 最后销毁。
    std::cout << '\n';
}
```

析构函数的名字是波浪号加类名，没有参数，没有返回类型，在对象的寿命结束时自动执行。输出是 `open1 open2 close2 close1`。同一个作用域里的对象按**与创建相反的顺序**销毁：后创建的 `second` 先销毁。这样安排是因为后创建的对象可能用到了先创建的对象，先创建的必须活得更久。

## 让析构函数管理一个真实的资源

上面的析构函数只打印了一行字。它真正的用处是归还资源。先看不用它时有多麻烦。假设一个函数要打开文件、写入几行，中途有两种情况要提前返回，手写出来是这样的。

```cpp
int save(int rows) {
    std::FILE* file = std::tmpfile();
    if (rows < 0) {
        std::fclose(file);   // 出口一：要记得关。
        return -1;
    }
    if (rows == 0) {
        std::fclose(file);   // 出口二：要记得关。
        return 0;
    }
    std::fputs("row", file);
    std::fclose(file);       // 出口三：要记得关。
    return rows;
}
```

三个出口，三处 `fclose`。以后有人在中间再加一个提前返回的分支，只要忘了写 `fclose`，文件就泄漏了，而且编译器不会提醒。

换一个办法：把文件交给一个对象，在构造函数里打开，在析构函数里关闭。无论函数从哪个出口离开，局部对象都会销毁，析构函数都会执行。打开 [file_guard.cpp](lifetime/file_guard.cpp)。

```cpp
class File {
public:
    File() : file_(std::tmpfile()) { std::cout << "open "; }
    ~File() {
        std::fclose(file_);
        std::cout << "close ";
    }
    File(const File&) = delete;              // 一个文件只能关一次，所以禁止复制。
    File& operator=(const File&) = delete;
    std::FILE* get() const { return file_; }

private:
    std::FILE* file_;
};

int save(int rows) {
    File file;
    if (rows < 0) return -1;   // 出口一：没有写任何 fclose。
    if (rows == 0) return 0;   // 出口二。
    std::fputs("row", file.get());
    return rows;               // 出口三。三个出口都会经过 file 的析构函数。
}
```

主函数依次调用 `save(-1)`、`save(0)`、`save(2)` 并打印返回值，输出是 `open close -1 open close 0 open close 2`。三次调用走了三个不同的出口，每一次都有一个 `close`，而 `save` 里一句 `fclose` 都没有。中间那两行 `= delete` 是在禁止复制这个对象，原因本篇后面会讲。

这种写法有一个正式的名字：让对象在构造时取得资源、在析构时自动归还资源，英文缩写是 **RAII**。上一章的三种智能指针都是这种写法的成品，它们管理的资源是堆上的内存。第 8 章的锁、第 9 章的缓冲区也会用同样的办法。

**改一处，先猜再运行：** 在 `save` 里 `File file;` 的下一行加一句 `if (rows == 2) return 99;`。输出的最后一段变成 `open close 99`。新加的出口没有写任何清理代码，文件照样被关闭了。

> 📝 **工程经验**：只要资源的申请和归还必须成对出现，真实工程就会把它包成一个这样的对象，因为函数的出口总会越改越多，靠人记一定会漏。有时候要做的收尾工作很零散，不值得专门写一个类，Infinity 为此准备了一个通用工具 `DeferFn`（`src/common/utility/defer_op.cppm`）：构造时交给它一段代码，它在析构函数里执行这段代码。它的定义很短，现在已经能看懂大半：有一个接收代码的构造函数，一行 `DeferFn(const DeferFn &) = delete;` 禁止复制，以及一个执行那段代码的析构函数 `~DeferFn() noexcept`。

## 复制一个对象时发生了什么？

假设你把搜索结果交给下一步排序。你可能想让双方各留一份，这就是复制。先看最简单的情况，[copy.cpp](lifetime/copy.cpp) 里的 `Hit` 只有一个整数成员。

```cpp
Hit original{7};
Hit copy = original;    // copy 在这一行出生，调用拷贝构造函数。
Hit existing{0};
existing = original;    // existing 早已存在，这里调用拷贝赋值运算符。

++copy.row;
existing.row += 2;
std::cout << original.row << ' ' << copy.row << ' ' << existing.row << '\n';
```

这里有两种看起来很像的复制，区别在于等号左边的对象是不是已经存在。

| 写法 | 左边的对象 | 调用哪个函数？ |
| --- | --- | --- |
| `Hit copy = original;` | 在这一行才出生。 | **拷贝构造函数**：用一个已有对象来构造新对象。 |
| `existing = original;` | 早已存在。 | **拷贝赋值运算符**：把一个已有对象的内容写进另一个已有对象。 |

`Hit` 没有写这两个函数，编译器自动生成了它们。自动生成的版本做的事情很简单：**把每个成员逐个复制过去**。对一个 `int` 成员来说这完全正确，复制以后三个对象各有各的 `row`，互不影响，输出是 `7 8 9`。

## 一个类自己管理一块内存

现在让类复杂一点：它在构造函数里用 `new[]` 申请一块内存，在析构函数里用 `delete[]` 归还。这是最朴素的 RAII。

```cpp
class Buffer {
public:
    Buffer() : data_(new int[3]{1, 2, 3}) {}   // 构造时申请一块能放三个整数的内存。
    ~Buffer() { delete[] data_; }               // 析构时归还这块内存。
    int* data() { return data_; }

private:
    int* data_;
};
```

只创建一个 `Buffer` 时一切正常：出生时申请，销毁时归还。问题出在复制的时候。

### 默认的拷贝只复制了地址：浅拷贝

[errors/shallow_copy.cpp](errors/shallow_copy.cpp) 是一个**故意写错**的程序，运行目标是 `s04_bad_shallow_copy`。它用的就是上面的 `Buffer`，没有手写任何拷贝函数。

```cpp
int main() {
    Buffer a;
    Buffer b = a;        // 默认的拷贝构造只把指针里的地址抄了一份，这叫浅拷贝。
    b.data()[0] = 9;
    std::cout << a.data()[0] << ' ' << b.data()[0] << ' ' << (a.data() == b.data()) << std::endl;
}   // b 先析构，释放数组。a 再析构，对同一个地址第二次执行 delete[]。
```

编译器生成的拷贝构造函数「把每个成员逐个复制过去」。`Buffer` 唯一的成员是指针 `data_`，所以被复制的是指针里保存的**地址**，堆上的三个整数并没有多出一份。

```text
执行完 Buffer b = a; 之后

  栈                         堆
  ┌──────────────┐
  │ a            │
  │   data_ ─────┼───┐      地址 500
  ├──────────────┤   ├────▶ ┌────┬────┬────┐
  │ b            │   │      │ 1  │ 2  │ 3  │
  │   data_ ─────┼───┘      └────┴────┴────┘
  └──────────────┘
  只有一块内存，却有两个对象都认为自己应该释放它。
```

图的左边是栈上的两个对象，它们的 `data_` 里保存着同一个地址 500。右边的堆上只有一个数组。这种只复制地址、不复制地址所指内容的复制叫**浅拷贝**。下面的表格记录了程序往下执行时发生的事。

| 刚执行完哪一行？ | `a.data_` | `b.data_` | 堆上地址 500 处的数组 | 现象 |
| --- | --- | --- | --- | --- |
| `Buffer a;` | 500 | b 还不存在。 | 1、2、3 | |
| `Buffer b = a;` | 500 | 500 | 1、2、3 | 两个指针相等。 |
| `b.data()[0] = 9;` | 500 | 500 | 9、2、3 | 改的是 b，a 读到的也变了。 |
| `main` 的右花括号，b 先析构 | 500 | 已销毁 | 已经释放 | a 的指针悬空了。 |
| a 接着析构 | 已销毁 | 已销毁 | 第二次被释放 | **重复释放**。 |

用上一章的办法构建并运行它。

```bash
cmake --build build/study --target s04_bad_shallow_copy
./build/study/04-classes/s04_bad_shallow_copy
```

本机输出的关键几行如下，地址和进程编号每次不同。

```text
9 9 1
==17094==ERROR: AddressSanitizer: attempting double-free on 0x602000000950 in thread T0:
    #1 0x000100741070 in Buffer::~Buffer() shallow_copy.cpp:7
    #3 0x0001007409b4 in main shallow_copy.cpp:19

0x602000000950 is located 0 bytes inside of 12-byte region [0x602000000950,0x60200000095c)
freed by thread T0 here:
    #1 0x000100741070 in Buffer::~Buffer() shallow_copy.cpp:7
    #3 0x000100740998 in main shallow_copy.cpp:19

previously allocated by thread T0 here:
    #1 0x000100740eac in Buffer::Buffer() shallow_copy.cpp:6
    #3 0x000100740784 in main shallow_copy.cpp:15

SUMMARY: AddressSanitizer: double-free shallow_copy.cpp:7 in Buffer::~Buffer()
```

第一行 `9 9 1` 是程序自己打印的。三个数分别说明：a 的第一个数变成了 9，b 的第一个数是 9，两个对象的指针相等。只改了 b，a 也跟着变，这已经不对了。

接下来是检查器的报告。错误种类是 `double-free`，重复释放。出错的位置是 `Buffer::~Buffer()`，也就是第 7 行的 `delete[] data_;`，它是从 `main` 的第 19 行（右花括号）调用的。`freed by` 一段说这块内存之前已经释放过一次，位置同样是析构函数，同样来自第 19 行。两次释放都发生在 `main` 的右花括号：第一次是 b 的析构，第二次是 a 的析构。

不开检查器直接运行这个程序，本机打印 `9 9 1` 以后被系统强行终止，退出码是 133。

### 手写拷贝构造和拷贝赋值：深拷贝

编译器生成的拷贝不符合这个类的需要，那就自己写。正确的复制应该让新对象申请**自己的**一块内存，再把内容逐个复制过去。这叫**深拷贝**。打开 [deep_copy.cpp](lifetime/deep_copy.cpp)，类里多了两个函数。

```cpp
// 拷贝构造：新对象先申请自己的一块内存，再把三个数逐个复制过去。这叫深拷贝。
Buffer(const Buffer& other) : data_(new int[3]) {
    for (int i = 0; i < 3; ++i) data_[i] = other.data_[i];
}

// 拷贝赋值：左边的对象早已有自己的内存，所以只复制内容，不复制地址。
Buffer& operator=(const Buffer& other) {
    for (int i = 0; i < 3; ++i) data_[i] = other.data_[i];
    return *this;
}
```

逐行来读。

- `Buffer(const Buffer& other)` 是拷贝构造函数。它是一个构造函数，参数是同类型对象的只读引用，`other` 就是被复制的那个对象。
- 初始化列表 `data_(new int[3])` 让新对象申请一块新内存。函数体里的循环把 `other` 的三个数复制到新内存里。
- `Buffer& operator=(const Buffer& other)` 是拷贝赋值运算符，写 `b = a` 时调用的就是 `b.operator=(a)`。这时左边的对象已经有自己的内存了，所以不需要再申请，只复制内容。
- `return *this;` 返回左边的对象自己，这样才能支持 `c = b = a` 这样连着写。

主函数与浅拷贝的例子一模一样，这次输出是 `1 9 0`。

```text
执行完 Buffer b = a; 之后（深拷贝）

  栈                         堆
  ┌──────────────┐          地址 500
  │ a            │          ┌────┬────┬────┐
  │   data_ ─────┼────────▶ │ 1  │ 2  │ 3  │
  ├──────────────┤          └────┴────┴────┘
  │ b            │          地址 600
  │   data_ ─────┼────────▶ ┌────┬────┬────┐
  └──────────────┘          │ 1  │ 2  │ 3  │
                            └────┴────┴────┘
  两个对象各自拥有一块内存，销毁时各自释放自己的那一块。
```

现在堆上有两个数组，a 和 b 各指向一个。三个输出分别说明：a 的第一个数仍然是 1，b 把自己的第一个数改成了 9，两个指针不相等。`main` 结束时两个析构函数各释放一块，没有重复。

这个示例里每个 `Buffer` 的大小固定是三个整数，所以拷贝赋值可以直接覆盖。如果大小可以变化，拷贝赋值就要先归还旧内存、再申请新内存，并且要小心 `a = a` 这种自己赋值给自己的情况，否则会先把自己的数据释放掉。这是手写这类函数容易出错的地方，也是后面推荐「能不手写就不手写」的原因之一。

> 📝 **工程经验**：Infinity 的位图类型 `BitmapType`（`src/parser/type/complex/bitmap_type.cpp`）是一个真实的「自己管理一块内存」的类，成员 `ptr` 指向一段用 `new uint64_t[...]` 申请的数组。它的拷贝构造函数做的事情和这里一模一样：先 `new` 一块新数组，再用 `memcpy` 把对方的内容整块复制过来。`memcpy` 是标准库里按字节成块复制内存的函数，作用相当于这里的循环。它的拷贝赋值运算符开头有一句 `if (this == &other) return *this;`，就是在防自己赋值给自己。

## 移动：不复制数据，只转交地址

深拷贝是对的，但是贵。设想 `Buffer` 里不是三个整数，而是一百万行向量。有些时候我们并不需要两份数据，只是想把数据从一个对象**交给**另一个对象，原来的对象之后不再使用。例如函数里造好一个大结果，要把它存进某个成员。这时再申请一百万行的内存并逐行复制，然后把原来的那一份释放掉，完全是浪费。

回忆上一章的独占指针：`std::move` 之后，新指针接过了地址，旧指针变空，堆上的数据一个字节都没有动。我们自己的类也可以支持这种操作，办法是再写两个函数：**移动构造函数**和**移动赋值运算符**。打开 [move_buffer.cpp](lifetime/move_buffer.cpp)。

```cpp
// 移动构造：不申请新内存，只把对方保存的地址抄过来，再把对方改成空指针。
Buffer(Buffer&& other) noexcept : data_(other.data_) { other.data_ = nullptr; }

// 移动赋值：左边的对象原来有自己的内存，要先归还，再接手对方的地址。
Buffer& operator=(Buffer&& other) noexcept {
    if (this != &other) {   // 自己移动给自己时什么都不做。
        delete[] data_;
        data_ = other.data_;
        other.data_ = nullptr;
    }
    return *this;
}
```

和拷贝的两个函数对照着读，有三处不同。

- 参数类型从 `const Buffer&` 变成了 `Buffer&&`。两个 `&` 连在一起叫**右值引用**，它表示「传进来的这个对象，调用方已经同意把它的东西拿走」。因为要修改对方，所以没有 `const`。本篇后面有一节专门讲它。
- 函数体里没有 `new`，也没有循环。移动构造只做两件事：把对方的地址抄过来，把对方的指针改成 `nullptr`。
- 圆括号后面多了一个 `noexcept`，它是一个承诺：这个函数不会抛出异常。为什么移动操作要做这个承诺，后面也有一节专门讲。

主函数如下。

```cpp
Buffer a;
const int* place = a.data();   // 记下堆上数组的地址。
Buffer b = std::move(a);       // 移动构造。
std::cout << (b.data() == place) << ' ' << (a.data() == nullptr) << ' ';
Buffer c;
c = std::move(b);              // 移动赋值。
std::cout << (c.data() == place) << ' ' << (b.data() == nullptr) << ' ' << c.data()[0] << '\n';
```

输出是 `1 1 1 1 1`。假设 a 的数组在地址 500，c 出生时申请的数组在地址 700。

| 刚执行完哪一行？ | `a.data_` | `b.data_` | `c.data_` | 地址 500 的数组 | 地址 700 的数组 |
| --- | --- | --- | --- | --- | --- |
| `Buffer a;` | 500 | 还不存在 | 还不存在 | 1、2、3，归 a | 还不存在 |
| `Buffer b = std::move(a);` | 空 | 500 | 还不存在 | 没有动，归 b | 还不存在 |
| `Buffer c;` | 空 | 500 | 700 | 没有动，归 b | 1、2、3，归 c |
| `c = std::move(b);` | 空 | 空 | 500 | 没有动，归 c | 已被 c 释放 |
| `main` 结束 | 销毁，对空指针 `delete[]` 什么也不做 | 同左 | 销毁，释放地址 500 | 已归还 | 早已归还 |

五个 1 各证明一件事。第一个 1：b 拿到的就是原来的地址，数组没有搬家。第二个 1：a 的指针被改成了空。第三、第四个 1：移动赋值之后，c 拿到了同一个地址，b 变空。第五个 1：数组的第一个元素仍然能读，数据完好。

### 移动之后，原对象里还剩什么？

看表格里 a 那一列。移动之后 a **仍然是一个活着的对象**，它要到 `main` 结束才销毁，届时它的析构函数照常执行。所以移动构造函数必须把它留在一个「析构时不会出事」的状态，在这里就是空指针，因为对空指针执行 `delete[]` 是允许的，什么也不做。

这就是 `other.data_ = nullptr;` 这一行的全部意义。把它去掉，移动就退化成了浅拷贝。

**改一处，在检查器下运行：** 把移动构造函数里的 `other.data_ = nullptr;` 删掉，然后用上一章教的命令编译运行。

```bash
clang++ -std=c++20 -g -fsanitize=address 04-classes/lifetime/move_buffer.cpp -o /tmp/move_checked && /tmp/move_checked
```

本机先打印 `1 0 1 1 1`，第二个数变成了 0，说明 a 的指针没有被清空。接着检查器报告 `attempting double-free`，位置是 `Buffer::~Buffer()`：a 和 c 在 `main` 结束时释放了同一块内存。

对于被移动过的对象，通用的规则是：**可以销毁它，可以给它重新赋值，除此之外不要再用它。** 不同的类型在移动后留下什么状态由各自决定，标准库的智能指针保证留下空指针，其他类型不一定有这样明确的保证。

> 📝 **工程经验**：Infinity 的 `BitmapType` 的移动构造函数（`src/parser/type/complex/bitmap_type.cpp`）写的是 `BitmapType::BitmapType(BitmapType &&other) noexcept : ptr(other.ptr), count(other.count)`，函数体里是 `other.ptr = nullptr;` 和 `other.count = 0;`。抄走地址，再把对方置空，与这里的三行完全对应。头文件 `bitmap_type.h` 里它的移动构造和移动赋值的声明末尾都带着 `noexcept`。数据库里一个值会在算子之间传递很多次，每次都深拷贝一遍位图是承受不起的，所以这类拥有内存的值类型都会提供移动操作。

## 三法则、五法则和零法则

回头数一数，为了让 `Buffer` 正确地管理一块内存，我们一共接触了五个函数。它们统称**特殊成员函数**，不写时编译器会按「逐个成员处理」的规则自动生成。

| 函数 | 写法 | 什么时候调用？ |
| --- | --- | --- |
| 析构函数 | `~Buffer()` | 对象销毁时。 |
| 拷贝构造函数 | `Buffer(const Buffer& other)` | 用已有对象创建新对象，`Buffer b = a;`。 |
| 拷贝赋值运算符 | `Buffer& operator=(const Buffer& other)` | 已有对象之间赋值，`b = a;`。 |
| 移动构造函数 | `Buffer(Buffer&& other) noexcept` | 用同意被接手的对象创建新对象，`Buffer b = std::move(a);`。 |
| 移动赋值运算符 | `Buffer& operator=(Buffer&& other) noexcept` | 把同意被接手的对象赋给已有对象，`b = std::move(a);`。 |

围绕这五个函数有三条流传很广的经验。

**三法则。** 一个类只要需要手写析构函数、拷贝构造、拷贝赋值三者中的任何一个，通常三个都要手写。浅拷贝的例子已经说明了原因：手写析构函数说明这个类在管理资源，而编译器生成的拷贝只会复制地址，一定会造成重复释放。

**五法则。** 在三法则的基础上再加上移动构造和移动赋值，一共五个。不写移动操作程序也是对的，只是每次都走深拷贝，会慢。

**零法则。** 最好的情况是五个函数一个都不用写。办法是不让类直接持有裸指针，而是把资源交给一个已经把这五件事做对了的成员，例如 `std::vector` 或 `std::unique_ptr`。编译器自动生成的五个函数会逐个成员去调用成员自己的对应函数，成员做对了，整个类就对了。

打开 [rule_of_zero.cpp](lifetime/rule_of_zero.cpp)，这是 `Buffer` 的第四个版本，也是最短的一个。

```cpp
class Buffer {
public:
    Buffer() : data_{1, 2, 3} {}
    int* data() { return data_.data(); }

    // 这里没有写析构函数、拷贝构造、拷贝赋值、移动构造、移动赋值。
    // 编译器生成的版本会逐个成员去做，而 vector 自己已经把这五件事做对了。

private:
    std::vector<int> data_;   // vector 负责申请、深拷贝、移动和释放。第 5 章会专门讲它。
};

int main() {
    Buffer a;
    Buffer b = a;              // 编译器生成的拷贝构造调用 vector 的拷贝构造，得到深拷贝。
    b.data()[0] = 9;
    std::cout << a.data()[0] << ' ' << b.data()[0] << ' ' << (a.data() == b.data()) << ' ';
    const int* place = a.data();
    Buffer c = std::move(a);   // 编译器生成的移动构造调用 vector 的移动构造，只转交地址。
    std::cout << (c.data() == place) << '\n';
}
```

输出是 `1 9 0 1`。前三个数和手写深拷贝的结果一样，第四个数说明移动也只是转交了地址。类里没有一个 `new`，没有一个 `delete`，没有任何一个特殊成员函数，行为却和前面手写了四个函数的版本一样正确。

如果成员是独占指针呢？看 [move.cpp](lifetime/move.cpp)。

```cpp
struct Page {
    std::unique_ptr<int> data;
};
```

独占指针不能复制、只能移动。编译器为 `Page` 生成特殊成员函数时发现成员不能复制，于是 `Page` 也自动变成了不能复制、只能移动的类型。`Page b = std::move(a);` 可以通过，移动后 `a.data` 是空的；如果写 `Page b = a;`，编译器会拒绝。输出 `1 1 7` 的三项分别是：a 已空，b 被移走后也空，c 最终拿到了 7。

三条法则可以合成一句话：**要么五个都不写（首选），要么想清楚以后五个一起考虑。** 最危险的是只写了析构函数、忘了其余四个，这正是浅拷贝那个例子的情况。

> 📝 **工程经验**：真实工程里绝大多数的类都遵守零法则，成员是 `std::vector`、`std::string`、`std::unique_ptr` 这些已经管好自己的类型。原因很实际：手写五个函数很容易漏掉自己赋值、漏掉置空、漏掉某个新加的成员，而编译器生成的版本永远和成员列表保持一致。Hector 的 `FlatIndex`（`src/index/index.cppm`）有 `std::unique_ptr<Int8Codes> codes_;` 和 `std::vector<RowId> row_ids_;` 两个管理内存的成员，类里没有手写任何拷贝或移动函数。只有 `BitmapType`、`BufferHandle` 这类直接和裸指针或引用计数打交道的底层类型，才需要老老实实把五个都写出来。

## 怎样看出编译器选中了哪一个函数？

五个函数里有四个都可以由一个等号触发。[special.cpp](lifetime/special.cpp) 里的 `Trace` 不管理任何资源，只在每个函数里打印一个词，专门用来观察到底调用了谁。

```cpp
struct Trace {
    Trace() = default;
    Trace(const Trace&) { std::cout << "copy "; }
    Trace& operator=(const Trace&) {
        std::cout << "assign ";
        return *this;
    }
    Trace(Trace&&) noexcept { std::cout << "move "; }
    Trace& operator=(Trace&&) noexcept {
        std::cout << "replace\n";
        return *this;
    }
};
```

第一次先遮住下表的右两列，逐行问自己两个问题：左边的对象是不是已经存在？右边有没有写 `std::move`？

| 主函数里的代码 | 具体调用 | 打印什么？ |
| --- | --- | --- |
| `Trace a;` | 无参构造函数按默认规则创建 a。 | 这一步没有输出。 |
| `Trace b = a;` | b 在这一句出生，右边没有 `std::move`，调用拷贝构造函数。 | `copy` |
| `b = a;` | b 已经存在，调用拷贝赋值运算符。 | `assign` |
| `Trace c = std::move(a);` | c 在这一句出生，右边同意被接手，调用移动构造函数。 | `move` |
| `c = std::move(b);` | c 已经存在，调用移动赋值运算符。 | `replace` |

**改一处：** 把 `Trace c = std::move(a);` 改成 `Trace c = a;`，第三个词会从 `move` 变成 `copy`。

<a id="rvalue"></a>

### 一个 & 和两个 & 的引用各能接住什么？

编译器靠什么在拷贝和移动之间做选择？靠的是等号右边那个表达式属于哪一类。

- 有名字、之后还能再用的东西叫**左值**，例如变量 `a`。别人之后还要用它，所以不能动它的内容。
- 用完就没有了的东西叫**右值**，例如字面量 `7`、函数返回的临时对象、`a + 1` 的结果。反正它马上要消失，把它的内容拿走不会影响任何人。

`std::move(a)` 的作用是把左值 `a` **当作**右值来对待。它自己不移动任何东西，只是一个标记，意思是「我保证之后不再使用 `a` 的内容了，你可以把它拿走」。真正搬东西的是被选中的移动构造函数或移动赋值运算符。

引用也相应地分成两种。打开 [rvalue_binding.cpp](lifetime/rvalue_binding.cpp)。

```cpp
void show(int&) { std::cout << "left "; }     // 左值引用：接住有名字、之后还要用的对象。
void show(int&&) { std::cout << "right "; }   // 右值引用：接住临时的值，或调用方明确交出来的对象。

// value 的类型是右值引用，但是 value 这个名字本身有名字、可以反复使用，所以它是左值。
void pass(int&& value) { show(value); }

int main() {
    int row{7};
    show(row);              // row 是有名字的变量。
    show(7);                // 7 是字面量，用完就没有了。
    show(std::move(row));   // std::move 不搬任何东西，只是把 row 标记成“允许被接手”。
    pass(8);
    std::cout << '\n';
}
```

两个 `show` 同名，参数类型不同，编译器根据实参是左值还是右值来选，输出是 `left right right left`。

| 调用 | 实参是什么？ | 选中哪个版本？ |
| --- | --- | --- |
| `show(row)` | 有名字的变量，左值。 | `show(int&)` |
| `show(7)` | 字面量，右值。 | `show(int&&)` |
| `show(std::move(row))` | 被标记为可以接手的对象，当作右值。 | `show(int&&)` |
| `pass(8)` 里面的 `show(value)` | `value` 是一个有名字的形参，左值。 | `show(int&)` |

最后一行是最容易想错的地方。`pass` 的形参 `value` 类型是 `int&&`，它接住了右值 8。但是在 `pass` 的函数体里，`value` 是一个有名字的变量，可以用很多次，所以它本身是左值。**类型是右值引用的变量，自己是左值。** 想把它继续当右值传下去，必须再写一次 `std::move`。

**改一处：** 把 `pass` 的函数体改成 `show(std::move(value));`，输出的最后一个词从 `left` 变成 `right`。

这就解释了上一章留下的问题。[composition.cpp](polymorphism/composition.cpp) 的构造函数写的是 `explicit Filter(std::unique_ptr<Scan> input) : input_(std::move(input)) {}`。形参 `input` 已经是调用方转交进来的独占指针了，但它在函数里有名字，是左值。要把它再转交给成员 `input_`，必须再写一次 `std::move`，否则就成了复制独占指针，编译不过。

三种引用能接住什么，汇总如下。

| 形参类型 | 能接住左值吗？ | 能接住右值吗？ | 常见用途 |
| --- | --- | --- | --- |
| `T&` | 能 | 不能 | 函数要修改调用方的对象。 |
| `const T&` | 能 | 能 | 函数只读，不关心对象从哪里来。拷贝构造的参数就是它。 |
| `T&&` | 不能 | 能 | 函数要把对象的内容拿走。移动构造的参数就是它。 |

## 移动操作为什么要写 noexcept？

`noexcept` 写在函数的参数列表后面，是函数对调用方的一个承诺：我不会抛出异常。异常是 C++ 报告错误的一种方式，第 6 章会讲，现在只需要知道「抛出异常」意味着函数做到一半突然中止。

这个承诺对移动操作特别重要，原因在 `std::vector` 的扩容上。上一章的[视图一篇](../03-memory/4-view.md)讲过，`vector` 装满以后要换一块更大的内存，把旧元素全部搬过去。搬的方式有两种：拷贝过去，或者移动过去。移动显然更快，但它有一个风险：移动会改动旧元素。如果搬到一半某个元素的移动构造抛出了异常，这时一部分元素已经被掏空，旧内存里的数据已经不完整，`vector` 没有办法恢复原状。而拷贝不改动旧元素，中途失败了把新内存丢掉就行。

所以 `vector` 的规则是：**只有元素的移动构造函数承诺了 `noexcept`，扩容时才用移动；否则退回去用拷贝。** 打开 [noexcept_grow.cpp](lifetime/noexcept_grow.cpp)。

```cpp
struct Row {
    Row() = default;
    Row(const Row&) { std::cout << "copy "; }
    Row(Row&&) noexcept { std::cout << "move "; }   // noexcept 是对调用方的承诺：这个函数不会抛出异常。
};

int main() {
    std::vector<Row> rows;
    rows.reserve(2);       // 先留出恰好两个位置。
    rows.emplace_back();   // 在末尾直接构造一个 Row，不产生拷贝也不产生移动。
    rows.emplace_back();
    std::cout << "grow: ";
    rows.emplace_back();   // 位置用完了，vector 换一块更大的内存，并把两个旧元素搬过去。
    std::cout << '\n';
}
```

`reserve(2)` 预留两个位置，`emplace_back()` 在末尾直接构造一个元素，这两个函数第 5 章会细讲。放第三个元素时位置不够，`vector` 扩容并搬走两个旧元素，输出是 `grow: move move`。

**改一处，先猜再运行：** 删掉移动构造函数后面的 `noexcept`。本机输出变成 `grow: copy copy`。代码里明明写了移动构造函数，`vector` 却不用它。对于内部有一大块内存的类型，这意味着每次扩容都要把所有元素深拷贝一遍，程序没有任何报错，只是悄悄变慢。

移动操作只是抄地址、置空指针，这些动作本来就不可能失败，所以给它们加上 `noexcept` 是如实陈述。规则很简单：**手写移动构造和移动赋值时，末尾都加上 `noexcept`。** 编译器自动生成的移动操作会根据成员的情况自动带上这个承诺，零法则在这里又省了一件事。

> 📝 **工程经验**：读 Infinity 时你会在很多函数末尾看到 `noexcept`，其中最需要认真对待的就是移动操作上的那些，例如 `src/parser/type/complex/uuid_type.h` 里 `UuidType(UuidType &&other) noexcept;` 和 `UuidType &operator=(UuidType &&other) noexcept;` 这一对。这些值类型会被大量装进 `vector`，少写一个 `noexcept`，容器每次扩容就从移动退化成拷贝。带了 `noexcept` 的函数如果真的抛出异常，程序会立刻终止，所以这个承诺不能随便许，只应该加在确实不会失败的函数上。

## 按值返回一个对象，到底拷贝了几次？

学了拷贝和移动以后，你可能会担心这样的代码：函数里造了一个很大的对象，然后 `return` 它。返回的时候是不是把整个对象拷贝了一遍？用会打印的 `Trace` 来实测。打开 [return_value.cpp](lifetime/return_value.cpp)。

```cpp
struct Trace {
    Trace() { std::cout << "make "; }
    Trace(const Trace&) { std::cout << "copy "; }
    Trace(Trace&&) noexcept { std::cout << "move "; }
};

Trace build() {
    Trace local;
    return local;   // 直接写名字。编译器会把 local 直接造在调用方准备好的位置上。
}

int main() {
    Trace result = build();
    std::cout << "end\n";
}
```

输出是 `make end`。既没有 `copy`，也没有 `move`，整个过程只构造了一次。

```text
你以为的过程                               实际发生的过程

  build 里的 local ──拷贝或移动──▶ result      build 直接在 result 的位置上构造对象
  （两个对象，搬一次）                        （从头到尾只有一个对象）
```

原因是编译器做了一项叫**返回值优化**的处理：调用 `build` 之前，`main` 已经为 `result` 留好了位置，并把这个位置告诉 `build`；`build` 里的 `local` 从一开始就造在那个位置上。函数返回时什么都不用搬，这种省掉拷贝和移动的做法统称**复制消除**。

**改一处，先猜再运行：** 在文件开头加上 `#include <utility>`，把 `return local;` 改成 `return std::move(local);`。输出变成 `make move end`，多了一次移动。写了 `std::move` 以后，返回的不再是「局部变量的名字」，编译器就不能把 `local` 直接造在调用方的位置上了，只能老老实实造一个再移动过去。好心加的 `std::move` 反而让程序变慢。

由此得到三条规则。

1. 返回局部对象时，**直接写名字**，不要加 `std::move`。
2. 按值返回大对象是 C++ 的正常写法，不用为了「避免拷贝」改成返回指针或者增加输出参数。即使某些情况下编译器没能省掉，它也会自动用移动而不是拷贝。
3. 只有返回的不是整个局部对象时，才需要考虑 `std::move`，例如返回当前对象的一个成员，而且确定当前对象之后不再使用。

> 📝 **工程经验**：第三条规则在 Hector 里有一个现成的例子。`src/index/top_k.cppm` 里的 `Take` 函数写的是 `return std::move(heap_);`，这里 `heap_` 是成员而不是局部变量，编译器不会自动移动成员，不写 `std::move` 就会把整个结果数组拷贝一份。函数声明末尾还有一个 `&&`，写成 `std::vector<Hit> Take() && {`，表示这个函数只能在一个即将丢弃的对象上调用，调用的地方写的是 `return std::move(top).Take();`（见 `src/index/flat_index_impl.cpp`）。而返回局部变量的地方是直接写名字的，例如 `src/core/table_impl.cpp` 里 `Table::Create` 的最后一句就是 `return table;`，这里的 `table` 是一个局部的独占指针，独占指针不能复制，这一句却能通过，正是因为返回局部变量时编译器会自动省掉复制或者改用移动。

## 明确禁止复制

有些对象根本不应该有第二份。数据库引擎、一个打开的文件、一把锁，复制它们没有意义，还可能造成重复释放。前面的 `File` 类里已经出现过禁止复制的写法，[no_copy.cpp](lifetime/no_copy.cpp) 把它单独拿出来。

```cpp
class Engine {
public:
    Engine() = default;
    Engine(const Engine&) = delete;             // 禁止用另一个对象来拷贝构造。
    Engine& operator=(const Engine&) = delete;  // 也禁止拷贝赋值。
};
```

`= delete` 写在函数声明后面，意思是「这个函数存在，但是不许调用」。它和 `= default` 相对：一个要求编译器生成，一个要求编译器拒绝。这里的 `= delete` 与释放内存的 `delete row;` 只是用了同一个单词，含义不同。

把下面两句临时加到这个例子的 `main` 里，看看编译器拒绝的是哪一句。

```cpp
Engine first{};
Engine second = first;
```

第一句使用默认构造函数，可以通过。第二句试图使用被 `= delete` 禁用的拷贝构造函数，编译器会报错并指出那个函数被标记为 `deleted`。

示例本身的 `main` 用了另一种方式来确认：`std::is_copy_constructible_v<Engine>` 是头文件 `<type_traits>` 提供的工具，它在编译时回答「这个类型能不能拷贝构造」，1 表示能，0 表示不能。输出 `1 0 0` 依次表示：能无参创建，不能拷贝构造，不能拷贝赋值。这类工具第 6 章讲模板时还会遇到，现在知道它是在「向编译器提问」就够了。

拷贝构造和拷贝赋值是两个函数，要禁止就两个一起禁止。

> 📝 **工程经验**：管理着独一无二的资源的类，都会在类定义里把这两行写出来，让误用在编译时就被拦住。Hector 的 `Engine`（`src/core/core.cppm`）里有 `Engine(const Engine &) = delete;` 和 `Engine &operator=(const Engine &) = delete;` 这一对，一个数据库引擎持有数据目录的锁和日志文件，复制一份没有任何合理的含义。Infinity 的 `BufferObj`（`src/storage/buffer/buffer_obj.cppm`）也有同样的两行。

## 复制一个句柄，多出来的是什么？

最后看一种介于「深拷贝」和「禁止复制」之间的设计。有些小对象的职责是代表「我正在使用某个资源」，这种对象常被叫作**句柄**。复制一个句柄，资源本身不复制，只是使用者多了一个。[handle.cpp](lifetime/handle.cpp) 用共享指针来演示。

```cpp
struct Handle {
    std::shared_ptr<int> page;
    long users() const { return page.use_count(); }
};

int main() {
    Handle table{std::make_shared<int>(7)};
    std::cout << table.users() << ' ';
    {
        Handle copy = table;                // 复制句柄：使用者从 1 个变成 2 个。
        std::cout << copy.users() << ' ';
        Handle reader = std::move(copy);    // 移动句柄：使用者换了人，总数还是 2 个。
        std::cout << reader.users() << ' ';
    }
    std::cout << table.users() << '\n';
}
```

`Handle` 遵守零法则，五个特殊成员函数都由编译器生成，实际工作交给成员 `page`。复制 `Handle` 就是复制共享指针，计数加 1。移动 `Handle` 就是移动共享指针，计数不变，被移走的 `copy` 变空。输出是 `1 2 2 1`。

**改一处：** 把 `Handle reader = std::move(copy);` 改成 `Handle reader = copy;`，第三个数字会从 2 变成 3，因为这时三个句柄都在使用同一份数据。

Infinity 的 `BufferHandle` 做的是同一件事，只是它没有用共享指针，而是自己手写了五个函数来增减使用计数。[下一篇之后的「读真实工程」](4-summary.md)会带你逐个函数读它。

下一篇：[继承和多态](3-polymorphism.md)


