# 第 4 章第 4 篇　读真实工程、小结、练习和自测

[回到本章目录](README.md)

## 读真实工程

**这一节第一遍学习可以跳过。** 它需要你手边有 Infinity 和 Hector 的源码，两个工程的网址和本课程对照的版本写在[源码导读](../source-guide/README.md)里。

### 逐个函数读 Infinity 的 BufferHandle

**缓冲区**是暂时放在内存里的一块数据，通常是从磁盘读上来的。内存有限，数据库要不断地把暂时不用的缓冲区换出去。于是它必须知道每一块缓冲区此刻有没有人在用，办法是给每块缓冲区配一个**使用计数**：有人开始用就加 1，用完就减 1，减到 0 才允许换出。

如果让使用者自己记得「用之前加 1、用完减 1」，一定会有人忘。Infinity 的办法是第 2 篇讲的 RAII：做一个小对象 `BufferHandle`，它活着就代表「我正在用这块缓冲区」，计数的增减全部放进它的特殊成员函数里。这和第 2 篇最后的 [handle.cpp](lifetime/handle.cpp) 是同一个思路，区别是 `handle.cpp` 把计数交给了共享指针，而 `BufferHandle` 自己手写。

先打开 `src/storage/buffer/buffer_handle.cppm`。类的私有部分只有两个成员。

```cpp
private:
    BufferObj *buffer_obj_{};

    void *data_{};
```

`buffer_obj_` 指向被使用的那块缓冲区对象，`data_` 指向缓冲区里的数据。两个都是裸指针，花括号给了它们空指针作为默认初值。按照上一章的规则，裸指针表示借用：`BufferHandle` 不负责释放缓冲区本身，它只负责那个使用计数。公开部分声明了五个特殊成员函数，正好是五法则的全部。

再打开 `src/storage/buffer/buffer_handle_impl.cpp`，对照下表一个一个读。表里的 `LoadInner()` 和 `UnloadInner()` 是 `BufferObj` 的两个私有函数，分别让使用计数加 1 和减 1，`BufferHandle` 能调用它们是因为第 1 篇讲过的那行 `friend class BufferHandle;`。

| 函数 | 源码里做了什么？ | 使用计数 | 对应本章的哪个示例？ |
| --- | --- | --- | --- |
| 拷贝构造 `BufferHandle(const BufferHandle &other)` | 初始化列表把对方的两个指针抄过来。如果 `buffer_obj_` 不为空，调用 `LoadInner()`。 | 加 1 | `handle.cpp` 里的 `Handle copy = table;` |
| 拷贝赋值 `operator=(const BufferHandle &other)` | 如果自己原来指着一块缓冲区，先对它 `UnloadInner()`。再抄对方的两个指针。如果新指针不为空，`LoadInner()`。 | 旧的减 1，新的加 1 | `deep_copy.cpp` 的拷贝赋值，都要先处理左边对象原有的东西 |
| 移动构造 `BufferHandle(BufferHandle &&other)` | 抄走对方的两个指针，再把对方的两个指针置为 `nullptr`。 | 不变 | `move_buffer.cpp` 的移动构造 |
| 移动赋值 `operator=(BufferHandle &&other)` | 如果自己原来指着一块缓冲区，先 `UnloadInner()`。抄走对方的指针，再把对方置空。 | 旧的减 1，新的不变 | `move_buffer.cpp` 的移动赋值 |
| 析构 `~BufferHandle()` | 如果 `buffer_obj_` 不为空，调用 `UnloadInner()`。 | 减 1 | `file_guard.cpp` 的析构函数 |

读的时候带着下面四个问题，它们都能用本章的知识回答。

1. **为什么每个函数里都有 `if (buffer_obj_)`？** 因为句柄可能是空的：默认构造出来的句柄是空的，被移动过的句柄也是空的。空句柄不代表任何使用，不能去增减计数。
2. **移动构造为什么要把对方置空？** 和 `move_buffer.cpp` 里 `other.data_ = nullptr;` 的原因相同。被移走的句柄之后仍然会析构，如果它的指针还在，析构函数会再减一次计数，同一次使用就被减了两回。
3. **如果这个类不手写拷贝构造，用编译器生成的版本会怎样？** 编译器只会把两个指针抄过去，不会调用 `LoadInner()`。于是两个句柄只对应一次加 1，却会在析构时减两次，这正是 `errors/shallow_copy.cpp` 里浅拷贝的毛病，只不过重复的不是 `delete`，而是「减计数」。
4. **析构函数里为什么包了一层 `try` 和 `catch`？** 这是第 6 章才讲的异常处理语法。源码里的英文注释解释了原因：析构函数默认带有 `noexcept` 的承诺，如果 `UnloadInner()` 抛出的异常从析构函数里漏出去，整个服务进程会被立刻终止，所以必须在这里接住并记录日志。

还有一处值得留意：在本课程对照的这个版本里，`BufferHandle` 的移动构造和移动赋值**没有**写 `noexcept`。按第 2 篇 [noexcept_grow.cpp](lifetime/noexcept_grow.cpp) 的实验，这意味着把 `BufferHandle` 放进 `std::vector`、遇到扩容时，`vector` 会用拷贝构造而不是移动构造来搬元素，每搬一个句柄就多做一次加 1 和一次减 1。结果仍然是正确的，只是多了开销。同一个工程里 `BitmapType`、`UuidType` 的移动操作都带着 `noexcept`。真实工程的代码并不处处完美，能看出这种差别，说明这一章学到位了。

最后，[源码导读的 Infinity 一篇](../source-guide/Infinity.md#memory)里有一张表，把「复制一个句柄、移动它、依次销毁」时计数怎样从 1 变到 2 再回到 0 推演了一遍，可以接着读。

### 其他可以对照的位置

| 去哪里看？ | 看什么？ | 用到哪一篇？ |
| --- | --- | --- |
| Infinity `src/parser/type/complex/bitmap_type.cpp` | 找到 `BitmapType` 的拷贝构造、移动构造、析构函数，指出哪一行是深拷贝的「申请新内存」，哪一行是移动的「把对方置空」。 | [第 2 篇](2-lifetime.md) |
| Infinity `src/parser/type/complex/row_id.h` | 数一数 `RowID` 重载了多少个运算符。找到 `operator<`，它比较的是哪个成员？ | [第 1 篇](1-data.md)的运算符重载 |
| Hector `src/index/api.cppm` 和 `src/index/index.cppm` | `VectorIndex` 有哪几个纯虚函数？`FlatIndex` 的声明里哪些地方写了 `final` 和 `override`？它的析构函数是虚函数吗，是从哪里看出来的？ | [第 3 篇](3-polymorphism.md) |
| Hector `src/core/core.cppm` | 找到 `Engine` 里两行 `= delete`。再找 `Open` 和 `OpenWith` 两个静态成员函数，它们的返回类型里包着 `std::unique_ptr<Engine>`，是这个类的工厂。 | [第 2 篇](2-lifetime.md)、[第 3 篇](3-polymorphism.md) |
| Infinity `src/executor/physical_operator.cppm` | 找到 `left_` 和 `right_` 两个成员以及 `left()`、`right()` 两个函数。成员是独占指针，函数返回的却是裸指针，为什么？ | [第 3 篇](3-polymorphism.md)的组合，上一章的「借用」 |

## 本章小结

1. **必须掌握**：类是说明书，对象是按说明书造出来的实体。`struct` 的成员默认公开，`class` 的成员默认私有。手里是对象用点号访问成员，手里是指针用箭头。
2. **必须掌握**：构造函数在对象创建时执行，用成员初始化列表给成员赋初值。析构函数在对象销毁时执行，同一作用域里的对象按与创建相反的顺序销毁。
3. **必须掌握**：成员函数通过隐藏的 `this` 指针知道自己在操作哪个对象。函数后面的 `const` 表示它不修改当前对象。
4. **必须掌握**：让对象在构造时取得资源、在析构时自动归还，这种写法叫 RAII。它保证函数无论从哪个出口离开，资源都会归还。
5. **必须掌握**：编译器生成的拷贝只会逐个复制成员。类里如果有一个自己负责释放的裸指针，默认拷贝就是浅拷贝，会导致重复释放。
6. **必须掌握**：深拷贝是申请新内存并复制内容。移动是抄走对方的地址，再把对方置空，堆上的数据不动。被移动过的对象只能销毁或重新赋值。
7. **必须掌握**：零法则是首选，让 `vector`、`unique_ptr` 这样的成员去管理资源，自己一个特殊成员函数都不写。确实要手写时，析构、拷贝构造、拷贝赋值、移动构造、移动赋值五个一起考虑，移动操作加 `noexcept`。
8. **必须掌握**：通过基类的引用或指针调用虚函数，执行的是对象实际类型的版本。按值传递会发生对象切片。会被当作基类使用的类，析构函数要写成虚函数。
9. **理解即可**：左值是有名字、之后还会用的对象，右值是马上要消失的值，`std::move` 只是把左值标记成可以被接手。返回局部对象时直接写名字，编译器会省掉拷贝。
10. **理解即可**：类的声明放在头文件，成员函数的定义放在源文件并以 `类名::` 开头，头文件第一行写包含保护。含虚函数的对象开头多一个指向虚函数表的指针。
11. **第一遍可以跳过**：联合体、`mutable`、友元、委托构造的细节。

## 动手练习

每道练习都要你自己新建文件，并在 [CMakeLists.txt](CMakeLists.txt) 的末尾照着已有条目登记目标，目标名请用 `s04_my_` 开头。

**练习 1（容易）：写一个带私有成员的类。** 新建 `data/my_range.cpp`。定义 `class Range`，有两个私有的 `int` 成员 `begin_` 和 `end_`；一个接收两个整数的构造函数，用初始化列表初始化它们；一个只读成员函数 `int size() const`，返回 `end_ - begin_`；再加一行 `bool operator==(const Range& other) const = default;`。在 `main` 里创建 `Range a{2, 5}; Range b{2, 5}; Range c{0, 5};`，打印 `a.size()`、`a == b`、`a == c`。应该看到 `3 1 0`。

**练习 2（容易）：把练习 1 的类拆成两个文件。** 新建目录 `data/my_split/`，仿照 [data/split/](data/split/main.cpp) 写出 `range.h`、`range.cpp`、`main.cpp`。头文件里只留声明，`size` 的函数体挪到 `range.cpp` 并写成 `int Range::size() const { ... }`。登记目标时 `add_executable` 要列出两个 `.cpp` 文件。输出仍应是 `3 1 0`。然后故意在登记时漏掉 `range.cpp`，读一读链接器的报错，再改回来。

**练习 3（中等）：把 Buffer 补成完整的五法则。** 新建 `lifetime/my_five.cpp`，把 [move_buffer.cpp](lifetime/move_buffer.cpp) 的 `Buffer` 类抄过来，把两行 `= delete` 换成 [deep_copy.cpp](lifetime/deep_copy.cpp) 里的拷贝构造和拷贝赋值。`main` 写成下面这样。

```cpp
Buffer a;
Buffer b = a;
Buffer c = std::move(a);
b = c;
std::cout << (b.data() != c.data()) << ' ' << (a.data() == nullptr) << ' ' << b.data()[0] << '\n';
```

应该看到 `1 1 1`。再用 `clang++ -std=c++20 -g -fsanitize=address` 编译运行一次，检查器不应该有任何报告。请对着代码说出 `main` 里四条语句各调用了五个函数中的哪一个。

**练习 4（中等）：加一种新操作，调用方一行不改。** 新建 `polymorphism/my_factory.cpp`。定义基类 `Operation`，有纯虚函数 `virtual const char* name() const = 0;` 和虚析构函数；两个派生类 `Scan` 和 `Limit`，分别返回 `"scan"` 和 `"limit"`；一个工厂函数 `std::unique_ptr<Operation> make(int kind)`，参数为 0 时创建 `Scan`，否则创建 `Limit`。在 `main` 里打印 `make(0)->name()` 和 `make(1)->name()`。应该看到 `scan limit`。然后再加一个派生类 `Sort`，让 `make(2)` 返回它，确认 `main` 里除了多打印一项以外不需要别的改动。

**练习 5（较难）：先预测，再验证。** 新建 `lifetime/my_trace.cpp`。定义一个 `Trace`，默认构造函数不打印，拷贝构造打印 `copy` 加空格，带 `noexcept` 的移动构造打印 `move` 加空格。写两个函数：`void by_value(Trace)` 打印 `v` 加空格，`void by_ref(const Trace&)` 打印 `r` 加空格。`main` 里依次执行下面五句。

```cpp
Trace a;
by_value(a);
by_ref(a);
by_value(Trace{});
by_value(std::move(a));
```

最后打印 `end` 并换行。运行之前先在纸上写出完整的输出，再对答案。应该看到 `copy v r v move v end`。请解释第三次调用 `by_value(Trace{})` 为什么既没有 `copy` 也没有 `move`。

## 自测题

**问题 1：** `Hit b = a;` 和 `b = a;` 分别调用哪个函数？怎样分辨？

<details>
<summary>查看答案</summary>

`Hit b = a;` 调用拷贝构造函数，因为 `b` 在这一行才出生。`b = a;` 调用拷贝赋值运算符，因为 `b` 早已存在。分辨的办法是看等号左边的对象是不是在这一句才被创建，语句开头有没有类型名。

</details>

**问题 2：** 一个类在构造函数里 `new[]` 了一个数组，在析构函数里 `delete[]`，除此之外什么都没写。执行 `Buffer b = a;` 以后，内存里是什么样子？程序结束时会发生什么？

<details>
<summary>查看答案</summary>

编译器生成的拷贝构造只复制指针里的地址，所以 `a` 和 `b` 的指针指向堆上的同一个数组，堆上只有一块内存，这是浅拷贝。程序结束时 `b` 先析构，释放这个数组；`a` 再析构，对同一个地址第二次执行 `delete[]`，这是重复释放，属于未定义行为。在地址检查器下会报告 `double-free`。

</details>

**问题 3：** 移动构造函数的函数体里通常做哪两件事？第二件事如果漏掉会怎样？为什么它的末尾要写 `noexcept`？

<details>
<summary>查看答案</summary>

第一件事是把对方保存的地址抄过来，第二件事是把对方的指针置为空。如果漏掉第二件，两个对象都保存着同一个地址，被移走的对象之后析构时会再释放一次，造成重复释放。写 `noexcept` 是因为 `std::vector` 扩容时只有在元素的移动构造承诺不抛异常时才会移动元素，否则会退回去逐个拷贝。

</details>

**问题 4：** 三法则、五法则、零法则各是什么？写新的类时应该优先选哪一个？

<details>
<summary>查看答案</summary>

三法则：需要手写析构函数、拷贝构造、拷贝赋值中的任何一个时，通常三个都要写。五法则：再加上移动构造和移动赋值，五个一起考虑。零法则：把资源交给 `vector`、`unique_ptr` 这类已经管好自己的成员，五个函数一个都不写，由编译器生成。应该优先选零法则，因为手写容易出错，而编译器生成的版本永远和成员保持一致。

</details>

**问题 5：** 函数 `void run(Operation op)` 接收的是基类对象，调用时传进去一个派生类 `Scan` 的对象，函数里调用 `op.name()` 这个虚函数。会执行基类的版本还是 `Scan` 的版本？怎样改才能执行 `Scan` 的版本？

<details>
<summary>查看答案</summary>

会执行基类的版本。按值传递时形参是一个新的 `Operation` 对象，复制时只留下了基类部分，这叫对象切片。把形参改成 `const Operation& op`，形参就只是原对象的另一个名字，虚函数会找到 `Scan` 的版本。

</details>

接下来可以学习[标准库如何管理一批记录](../05-standard/README.md)。
