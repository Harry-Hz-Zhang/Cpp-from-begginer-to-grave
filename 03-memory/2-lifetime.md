# 第 3 章第 2 篇　栈、堆和对象的寿命

[回到本章目录](README.md)

上一篇讲了「指针里存着地址」。这一篇讲地址指着的那个对象什么时候出生、什么时候消失。指针本身很简单，绝大多数与指针有关的错误，都是因为指针还在、它指着的对象却已经不在了。

## 函数结束了，什么还能留下？

**作用域**告诉你在哪一段代码里能使用某个名字。**生命周期**告诉你对象从什么时候起存在，到什么时候结束，后面也把它叫作对象的寿命。函数里的普通局部变量随函数调用创建，随函数返回销毁。程序通常把这些局部数据放在一块叫作**调用栈**的内存里，简称栈。函数每调用一次，就在栈上得到自己的一份局部变量。

运行 [stack.cpp](lifetime/stack.cpp)。

```cpp
void visit() {
    int visits{0};            // 每次进入函数都会重新初始化这个局部变量。
    static int total{0};      // 这个局部变量在两次调用之间保留上次的值。
    ++visits;
    ++total;
    std::cout << visits << ':' << total << ' ';
}
```

主函数调用了两次 `visit`，输出是 `1:1 1:2`。`visits` 每次进入函数都从 0 开始，第二次打印时仍然是 1。带 `static` 的局部变量 `total` 不放在栈上，它的名字只能在函数内使用，但它在整个程序运行期间只有一份，两次调用之间一直保留着上次的值，所以第二次打印时已经是 2。

### 一次函数调用怎样等另一次调用回来？

[frames.cpp](lifetime/frames.cpp) 里的 `visit` 又调用了自己，这叫递归。

```cpp
void visit(int level) {
    std::cout << "in" << level << ' ';
    if (level > 0) {
        visit(level - 1);   // 当前调用留在这里等，下一次调用得到自己的 level。
    }
    std::cout << "out" << level << ' ';
}
```

一次还没有返回的函数调用需要记住自己的参数、局部变量，以及回来后该接着执行哪里。栈上为一次调用保留的这一块区域叫作一个**栈帧**。主函数调用 `visit(2)` 以后，程序打印到 `in0` 的那一刻，栈上叠着四个栈帧。

```text
刚打印完 in0 的时刻

  栈（先调用的在下面，后调用的叠在上面）
  ┌────────────────────────┐
  │ visit 的栈帧 level = 0 │  ◀── 正在执行
  ├────────────────────────┤
  │ visit 的栈帧 level = 1 │      在等上面那次调用返回
  ├────────────────────────┤
  │ visit 的栈帧 level = 2 │      在等
  ├────────────────────────┤
  │ main 的栈帧            │      在等
  └────────────────────────┘
```

图里有三个名字都叫 `level` 的变量，它们各占一个栈帧，互不干扰。最上面的调用返回时，它的栈帧被整个丢弃，里面的 `level` 随之消失，下面那一层接着执行。

| 刚打印了什么？ | 当前函数正在做什么？ | 哪些调用仍然在等？ |
| --- | --- | --- |
| `in2` | 最外层用 1 再调用一次。 | 最外层的参数仍是 2。 |
| `in1` | 中间层用 0 再调用一次。 | 参数为 2 和 1 的调用都在等。 |
| `in0` | 现在条件为假，不再继续调用。 | 前两次调用仍然没有结束。 |
| `out0` | 最内层返回到中间层。 | 中间层接着执行，外层还在等。 |
| `out1` | 中间层返回最外层。 | 最外层继续执行。 |
| `out2` | 最外层返回到主函数。 | 主函数最后打印 `done`。 |

在输出 `out` 的那行设置断点。第一次暂停时，查看调试器里的调用栈窗口，依次选中三个 `visit`，就能看到同一个变量名对应 0、1、2 三个值。

**改一处：** 把入口改为 `visit(1)`，这次输出是 `in1 in0 out0 out1 done`。

## 想让数据活过函数返回，该放在哪里？

栈上的变量随函数返回而消失。如果一个函数要创建一份数据交给调用方长期使用，这份数据就不能放在栈上。C++ 提供了另一块内存，叫作**堆**。堆上的对象不随任何函数返回而销毁，它从 `new` 的那一刻开始存在，一直活到有人对它执行 `delete`。

看 [heap.cpp](lifetime/heap.cpp)。

```cpp
int* create_row() {
    int* local = new int{7};  // 动态创建一个整数。局部变量 local 只保存它的地址。
    return local;             // 返回的是地址的副本，函数结束时整数还活着。
}

int main() {
    int* row = create_row();
    std::cout << "row=" << *row << '\n';
    delete row;               // 这个例子由调用方负责释放。之后不能再读取 *row。
}
```

这里有两个不同的对象，它们的寿命要分开看。局部指针 `local` 在栈上，堆上的整数是另一个对象。

```text
create_row 里刚执行完 new 的时刻

  栈                               堆
  ┌──────────────────┐            ┌──────────────┐
  │ create_row 的栈帧 │            │              │
  │   local ─────────┼──────────▶ │   int，值 7   │
  ├──────────────────┤            │              │
  │ main 的栈帧       │            └──────────────┘
  │   row（还没有值） │
  └──────────────────┘
```

图的左边是栈，右边是堆。`local` 是栈上的指针变量，它保存着堆上那个整数的地址。函数返回时，`create_row` 的栈帧连同 `local` 一起消失，但地址已经复制给了 `main` 里的 `row`，堆上的整数原封不动。

| 时刻 | 局部变量 local | 堆上的整数 | 主函数的 row |
| --- | --- | --- | --- |
| `create_row` 中完成了 `new`。 | 它保存整数的地址。 | 它保存 7。 | 它还没拿到返回结果。 |
| 主函数拿到了返回值。 | 这个局部变量已经销毁。 | 它仍然保存 7。 | 它保存返回的地址。 |
| 执行了 `delete row;`。 | 它早已销毁。 | 这个整数已经销毁，存储空间也已归还。 | 指针变量还在，里面还是那个旧地址，但已经不能再通过它读取。 |

最后一行要特别留意：`delete row` 不会把 `row` 这个变量清空，它里面仍然存着原来的地址，只是那个地址上已经没有对象了。这种「地址还在、对象没了」的指针叫**悬空指针**。

堆和栈的主要区别是寿命由谁安排。栈上的局部变量跟随函数调用和作用域自动销毁，不用程序员操心。堆上的数据可以跨越函数边界，但程序必须自己记得在合适的时候释放，而且只能释放一次。

在 [array_heap.cpp](lifetime/array_heap.cpp) 中，`new int[3]{3, 5, 7}` 创建一个含三个整数的数组，返回首元素地址。读到 `delete[] rows;` 时，整个数组一次释放。`delete` 用于单个对象，`delete[]` 用于对应的动态数组，两者不能互换。

**改一处：** 把中间的 5 改成 50，输出变成 `3 50 7`。

## 最小的构造函数和析构函数

前面的例子里，堆上放的都是 `int`。一个整数出生和消失时什么也不会发生，所以「对象销毁」这件事在屏幕上看不见。为了看见它，我们需要一种在出生和消失时会各打印一行字的对象。

这要用到第 4 章才正式讲的两个概念。这里先用最少的语法把它们立起来，第 4 章的[对象的一生](../04-classes/2-lifetime.md)会完整讲。现在只需要记住下面两句话。

- **构造函数**是对象创建时自动执行的一段代码，它的名字和类型名相同。
- **析构函数**是对象销毁时自动执行的一段代码，它的名字是波浪号加类型名。

打开 [scope_object.cpp](lifetime/scope_object.cpp)。

```cpp
struct Page {
    int id;

    // 构造函数与类型同名，对象创建时自动执行。冒号后面的 id(n) 用参数 n 初始化成员 id。
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }

    // 析构函数的名字是波浪号加类型名，对象销毁时自动执行。
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    {
        Page page{1};
        std::cout << "use" << page.id << ' ';
    }   // page 是栈上的局部对象，它在这个右花括号处销毁，析构函数在这里执行。
    std::cout << "end\n";
}
```

逐行来读。`struct Page { ... };` 定义了一种新类型，每个 `Page` 对象里有一个整数 `id`。第 2 章用过的 `int`、`float` 是语言自带的类型，`Page` 是我们自己定义的类型。`Page page{1};` 创建一个 `Page` 对象，花括号里的 1 交给构造函数，构造函数把它存进 `id`，然后打印 `open1`。`page.id` 用点号读出对象里的成员。构造函数前面的 `explicit` 这里先照着写，第 4 章会解释。

输出是 `open1 use1 close1 end`。程序里没有任何一行调用了析构函数，`close1` 却出现了，而且恰好出现在 `use1` 和 `end` 之间。这说明 `page` 在内层右花括号处销毁时，析构函数被自动执行了。

**改一处，先猜再运行：** 去掉内层的那一对花括号，让 `Page page{1};` 直接写在 `main` 里。`close1` 会出现在哪里？实际输出变成两行，第一行是 `open1 use1 end`，第二行是 `close1`。因为这时 `page` 要活到 `main` 的右花括号才销毁，那已经在打印 `end` 之后了。

## new 和 delete 各做了两件事

现在把同一个 `Page` 放到堆上。打开 [object_heap.cpp](lifetime/object_heap.cpp)，`Page` 的定义与上面相同，只看主函数。

```cpp
int main() {
    Page* raw = new Page{1};   // new 先在堆上分配一块空间，再在这块空间上执行构造函数。
    std::cout << "use" << raw->id << ' ';   // 指针后面用箭头访问成员。
    delete raw;                // delete 先执行析构函数，再把这块空间还给堆。
    std::cout << "end\n";
}
```

`raw->id` 的意思是「按照 `raw` 里的地址找到对象，再读它的成员 `id`」，它和 `(*raw).id` 等价，第 4 章会再讲一次。输出仍然是 `open1 use1 close1 end`，但是这次每个词出现的原因不一样了。

| 写了什么 | 第一步 | 第二步 |
| --- | --- | --- |
| `new Page{1}` | **分配**：向堆要一块放得下一个 `Page` 的空间。 | **构造**：在这块空间上执行构造函数，于是打印 `open1`。 |
| `delete raw` | **析构**：执行析构函数，于是打印 `close1`。 | **释放**：把这块空间还给堆。 |

「有了空间」和「有了对象」是两件事。`new` 把它们连在一起做了，`delete` 再按相反的顺序拆开。后面你会遇到只做其中一半的写法：第 5 章 `vector` 的 `reserve` 只分配空间、不构造元素，本章[进阶选读](5-advanced.md)里的定位构造只构造、不分配。

```text
刚执行完 Page* raw = new Page{1}; 的时刻

  栈（main 的栈帧）                 堆
  ┌──────────────────┐            ┌───────────────┐
  │ raw              │            │ Page 对象      │
  │   保存一个地址 ───┼──────────▶ │   id = 1      │
  └──────────────────┘            └───────────────┘
  raw 只是一个普通的指针。它销毁时什么也不会做，
  所以堆上的 Page 必须由写代码的人记得执行 delete。
```

图的左边是栈上的指针变量 `raw`，右边是堆上的 `Page` 对象。箭头表示 `raw` 保存着对象的地址。裸指针不负责任何事：`main` 结束时 `raw` 这个变量会消失，但它消失的时候不会顺手去释放右边的对象。

### 忘记写 delete 会怎样？

[errors/leak.cpp](errors/leak.cpp) 与上面的程序只差一行：它故意没有写 `delete raw;`。这是本章第一个**故意写错**的程序，它的运行目标叫 `s03_bad_leak`。在 CLion 右上角的下拉框里选中它再运行，或者在工程根目录执行下面两行命令。

```bash
cmake --build build/study --target s03_bad_leak
./build/study/03-memory/s03_bad_leak
```

如果你一直用 CLion，构建目录是 `cmake-build-debug`，把命令里的 `build/study` 换成它即可。本机的实际输出如下。

```text
open1 use1 end
```

`close1` 不见了。堆上的 `Page` 从来没有被析构，它占的空间也没有归还。程序没有崩溃，没有警告，看起来一切正常。这种「申请了却再也没有归还」的错误叫**内存泄漏**。一个小程序泄漏几个字节，程序退出时操作系统会统一收走，看不出后果。但是数据库服务要连续运行几个月，每处理一次请求泄漏一点，内存最终会被耗尽。

泄漏难查，就是因为它不报错。macOS 自带一个叫 `leaks` 的命令，可以在程序退出时检查有没有泄漏。

```bash
leaks --atExit -- ./build/study/03-memory/s03_bad_leak
```

本机输出很长，关键的是下面几行。

```text
Process 17337: 1 leak for 16 total leaked bytes.

STACK OF 1 INSTANCE OF 'ROOT LEAK: <malloc in main>':
3   leak                                  0x104ae04fc main + 20  leak.cpp:11
2   libc++abi.dylib                       0x19db9d3c0 operator new(unsigned long) + 52
```

第一行说发现了 1 处泄漏。下面的调用栈从下往上读：`operator new` 是 `new` 背后负责分配空间的函数，调用它的是 `main`，位置在 `leak.cpp` 第 11 行，正是写着 `new Page{1}` 的那一行。进程编号 17337 和十六进制地址每次运行都不同。

> 📝 **工程经验**：真实工程里几乎看不到成对出现的裸 `new` 和 `delete`，因为只要中间有一个提前返回的分支，`delete` 就可能被跳过。常见做法是 `new` 出来的地址当场交给一个会自动释放的对象保管。Hector 的 `src/core/table_impl.cpp` 里，`Table::Create` 写的是 `std::unique_ptr<Table> table(new Table(std::move(schema), options.max_rows));`，`new` 的结果一出生就进了独占指针。这个函数后面的循环里有两处 `HECTOR_ASSIGN_OR_RETURN`，它们在出错时会让函数提前返回，这两个出口都不用再操心释放。[第 3 篇](3-owner.md)就讲这种独占指针。

<a id="asan"></a>

## 让错误现形：地址检查器

泄漏至少不会让程序算错。下面三种错误更危险，因为它们会读写不属于自己的内存，而且普通运行时经常「看起来没事」。

C++ 标准把这类行为统称为**未定义行为**：语言不保证会发生什么，程序可能崩溃，可能打印一个奇怪的数，也可能碰巧打印出正确的值。最后一种情况最坑人，因为它会让你以为代码是对的。

为了让这类错误稳定地暴露出来，编译器提供了一个叫**地址检查器**的工具，英文名是 AddressSanitizer，常缩写成 ASan。打开它以后，编译器会在每一次读写内存的地方多插入一小段检查代码，程序一旦碰了不该碰的内存，就立刻停下来打印一份报告。

打开它的办法是在编译和链接时都加上 `-fsanitize=address`。本章已经在 [CMakeLists.txt](CMakeLists.txt) 里替几个名字以 `s03_bad_` 开头的目标加好了，你可以翻到文件末尾看一眼。这些目标有三个特点：它们不参加默认构建，要点名才会编译；它们没有自动测试；它们运行的结果就是一份报错。

如果想让任意一个示例在检查器下运行，可以不经过 CMake，直接用一条命令编译单个文件。

```bash
clang++ -std=c++20 -g -fsanitize=address 03-memory/lifetime/heap.cpp -o /tmp/heap_checked
/tmp/heap_checked
```

`-g` 让报告里能显示文件名和行号，`-o` 后面是生成的程序放在哪里。没有错误的程序在检查器下运行，输出和平时完全一样。

### 错误一：释放以后继续使用

[errors/use_after_delete.cpp](errors/use_after_delete.cpp) 只有三行有用的代码。

```cpp
int* row = new int{7};
delete row;                  // 堆上的整数在这里已经归还。
std::cout << *row << '\n';   // row 仍然保存着旧地址，它现在是一个悬空指针。
```

先不开检查器，用上面那条 `clang++` 命令去掉 `-fsanitize=address` 编译运行。本机连续运行三次都打印 `6`，没有崩溃。写进去的明明是 7，读出来却是 6，而且程序正常退出。这就是未定义行为的样子：结果是错的，却没有任何提示。你的电脑上可能打印别的数。

再运行带检查器的目标 `s03_bad_use_after_delete`。

```bash
cmake --build build/study --target s03_bad_use_after_delete
./build/study/03-memory/s03_bad_use_after_delete
```

本机报告的前半部分如下，地址和进程编号每次不同。

```text
==17031==ERROR: AddressSanitizer: heap-use-after-free on address 0x602000000950 at pc 0x000100024734 bp 0x00016fdd9380 sp 0x00016fdd9378
READ of size 4 at 0x602000000950 thread T0
    #0 0x000100024730 in main use_after_delete.cpp:7

0x602000000950 is located 0 bytes inside of 4-byte region [0x602000000950,0x602000000954)
freed by thread T0 here:
    #0 0x0001009c4558 in _ZdlPv+0x74 (libclang_rt.asan_osx_dynamic.dylib:arm64e+0x50558)
    #1 0x0001000246dc in main use_after_delete.cpp:6

previously allocated by thread T0 here:
    #0 0x0001009c4150 in _Znwm+0x74 (libclang_rt.asan_osx_dynamic.dylib:arm64e+0x50150)
    #1 0x000100024664 in main use_after_delete.cpp:5
```

报告很长，但只需要会读四处。

| 看哪里？ | 这次写着什么？ | 它告诉你什么？ |
| --- | --- | --- |
| 第一行 `ERROR:` 后面的词 | `heap-use-after-free` | 错误的种类：堆上的内存释放以后又被使用了。 |
| 第二行 | `READ of size 4` | 出错的动作：读了 4 个字节，正好是一个 `int`。 |
| 紧跟着的 `#0` 行 | `main use_after_delete.cpp:7` | 出错的位置：第 7 行，也就是 `*row`。 |
| `freed by` 和 `previously allocated by` 下面的行 | 第 6 行和第 5 行 | 这块内存在第 5 行申请，在第 6 行释放。 |

`_ZdlPv` 和 `_Znwm` 是 `delete` 和 `new` 背后两个函数在机器里的名字，看到它们知道是释放和分配就够了。读报告时永远先找自己文件名所在的那几行，其余的行可以先不管。

### 错误二：读到数组外面

[errors/out_of_bounds.cpp](errors/out_of_bounds.cpp) 重现了第 2 章提过的错误：循环条件把 `i < 3` 写成了 `i <= 3`。

```cpp
int row[3]{3, 5, 7};
int total{0};
for (int i = 0; i <= 3; ++i) {   // 正确的条件是 i < 3，这里多走了一步。
    total += row[i];             // i 等于 3 时，row[3] 已经在数组外面。
}
std::cout << total << '\n';
```

不开检查器时，本机打印 `17`。三个数加起来应该是 15，多出来的 2 是数组后面那个位置上碰巧放着的东西。程序没有崩溃。运行 `s03_bad_out_of_bounds`，本机报告的关键几行如下。

```text
==17046==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x00016b9f930c at pc 0x0001044049bc bp 0x00016b9f92d0 sp 0x00016b9f92c8
READ of size 4 at 0x00016b9f930c thread T0
    #0 0x0001044049b8 in main out_of_bounds.cpp:8

  This frame has 1 object(s):
    [32, 44) 'row' (line 5) <== Memory access at offset 44 overflows this variable
```

错误种类是 `stack-buffer-overflow`，意思是访问越过了栈上一个变量的边界。最后一行甚至说出了变量名：`row` 占据栈帧里第 32 到第 44 个字节（不含 44），而这次访问落在第 44 个字节上，刚好越界一格。

### 错误三：返回局部变量的地址

[errors/dangling_local.cpp](errors/dangling_local.cpp) 里的函数返回了自己栈帧里一个变量的地址。

```cpp
int* create_row() {
    int local{7};
    return &local;   // local 在函数返回时销毁，带出去的地址随即失效。
}
```

这个错误编译器自己就能看出来。构建 `s03_bad_dangling_local` 时，本机编译器给出下面的警告。

```text
dangling_local.cpp:6:13: warning: address of stack memory associated with local variable 'local' returned [-Wreturn-stack-address]
```

警告不会阻止程序生成。直接运行它，本机打印 `7`，看起来完全正确，因为那个栈帧虽然作废了，里面的字节暂时还没有被别的调用覆盖。这正是前面说的「偶尔打印出原值也不能说明写法正确」。检查器默认不检查这种情况，需要在运行时多给一个选项。

```bash
ASAN_OPTIONS=detect_stack_use_after_return=1 ./build/study/03-memory/s03_bad_dangling_local
```

本机这时报告 `ERROR: AddressSanitizer: stack-use-after-return`，位置是 `dangling_local.cpp:11`，也就是 `main` 里读 `*row` 的那一行。

对比 [heap.cpp](lifetime/heap.cpp) 就能明白堆存在的理由：同样是「函数创建一个整数并把地址交给调用方」，放在栈上的版本是错的，放在堆上的版本是对的。

### 四种错误放在一起

| 错误 | 一句话描述 | 普通运行时本机的表现 | 检查器报告的种类 |
| --- | --- | --- | --- |
| 内存泄漏 | 申请了没有归还。 | 没有任何异常。 | macOS 上的检查器不报告，要用 `leaks` 命令。 |
| 悬空指针 | 对象没了，还按旧地址去读写。 | 打印了错误的数，正常退出。 | `heap-use-after-free` 或 `stack-use-after-return` |
| 越界访问 | 读写到数组范围以外。 | 打印了错误的数，正常退出。 | `stack-buffer-overflow` 或 `heap-buffer-overflow` |
| 重复释放 | 同一块内存释放了两次。 | 程序被系统强行终止。 | `double-free`，第 4 章会遇到。 |

> 📝 **工程经验**：这些错误靠肉眼很难找，所以认真的 C++ 工程都把「在检查器下跑一遍测试」当成日常步骤。Hector 的顶层 `CMakeLists.txt` 让每个目标都经过 `hector_apply_sanitizers`；它的 `src/server/main.cpp` 里还专门定义了 `__asan_default_options` 这个函数，用来在程序启动时给检查器设置默认选项。Infinity 的顶层 `CMakeLists.txt` 里则有 `ENABLE_SANITIZER_ADDRESS` 这个开关。检查器会让程序明显变慢、多占内存，所以它只在开发和测试时打开，正式发布的版本不带。

下一篇：[谁负责释放：三种智能指针](3-owner.md)

