# 第 3 章第 6 篇　读真实工程、小结、练习和自测

[回到本章目录](README.md)

## 读真实工程

**这一节第一遍学习可以跳过。** 它需要你手边有 Hector 和 Infinity 的源码，两个工程的网址和本课程对照的版本写在[源码导读](../source-guide/README.md)里。等学完第 4 章再回来读，会更顺。

下面每一行给出一个真实位置，以及读它时应该用到本章的哪一篇。前面各篇 📝 提示里出现过的位置，这里不再重复。

| 去哪里看？ | 看什么？ | 用到哪一篇？ |
| --- | --- | --- |
| Hector `src/distance/distance.cppm` | 找到 `DistanceFn` 这个类型别名，说出它的三个参数分别是什么，返回什么。再找两个同名的 `GetDistanceFn`，它们返回的就是这种函数指针。 | [第 1 篇](1-address.md)的函数指针 |
| Hector `src/common/types.cppm` | 找到 `DenseVectorAccessor`。它的 `Get` 返回 `std::span<const float>`。读它上方的两行注释，说出调用者要遵守的前提，以及这个视图的有效期。 | [第 4 篇](4-view.md)的视图 |
| Hector `src/index/index.cppm` | 在 `FlatIndex` 的私有成员里找一个裸指针和一个独占指针，判断哪个是借来的、哪个是自己拥有的。 | [第 3 篇](3-owner.md)末尾的表 |
| Hector `src/storage/file_wal_impl.cpp` | 找到 `FileHandle` 的定义和 `WriteSnapshot` 函数，数一数这个函数有几个可能提前返回的地方，再找一找函数体里有几处直接调用 `fclose`。 | [第 3 篇](3-owner.md)的自定义删除器 |
| Infinity `src/executor/physical_operator.cppm` | 读 `PhysicalOperator` 构造函数的参数表，判断 `left`、`right`、`load_metas` 三个参数里，哪些是独占、哪些是共享。 | [第 3 篇](3-owner.md)的函数签名 |
| Infinity `src/storage/buffer/buffer_handle.cppm` | 在类的 `private` 部分找到它保存的两个指针。它们都是裸指针，想一想：这个类对它们指向的东西负不负责？ | 留给第 4 章回答 |

最后一行的问题本章回答不了。`BufferHandle` 保存的是裸指针，却在析构时要做一件「归还」的事。一个类怎样自己管理资源、复制和移动它时会发生什么，是第 4 章[对象的一生](../04-classes/2-lifetime.md)的主题。

## 本章小结

1. **必须掌握**：指针变量里保存的是另一个对象的地址。`&x` 取得地址，`*p` 按地址访问对象，`p = &y` 改的是指针自己，`*p = 9` 改的是它指向的对象。
2. **必须掌握**：引用是已有对象的另一个名字，必须在声明时绑定，之后不能改绑。函数按引用接收参数才能改到调用方的变量。
3. **必须掌握**：栈上的局部变量随函数返回自动销毁。堆上的对象从 `new` 活到 `delete`，必须有人负责释放，而且只能释放一次。
4. **必须掌握**：`new` 等于分配空间加执行构造函数，`delete` 等于执行析构函数加释放空间。析构函数是对象销毁时自动执行的代码。
5. **必须掌握**：独占指针 `unique_ptr` 是一个栈上的小对象，它在自己的析构函数里替我们执行 `delete`。它不能复制，只能用 `std::move` 转交。
6. **必须掌握**：从形参类型读所有权。裸指针和引用表示借用，按值接收 `unique_ptr` 表示接管，按值接收 `shared_ptr` 表示多一个持有者。
7. **必须掌握**：泄漏、悬空指针、越界、重复释放这四种错误在普通运行时常常看起来没事。用 `-fsanitize=address` 打开地址检查器，读报告时先找错误种类和自己文件的行号。
8. **理解即可**：共享指针 `shared_ptr` 用堆上的控制块记录持有者数量，减到 0 时释放对象。两个对象用共享指针互相持有会造成循环引用，其中一个方向要改用弱指针 `weak_ptr`。
9. **理解即可**：`span` 和 `string_view` 是视图，只记起点和长度，不拥有数据。原容器扩容或原对象销毁后，视图就悬空了。临时对象活到所在语句结束。
10. **第一遍可以跳过**：`void*`、按字节查看内存、`alignas`、定位构造、`mmap`。

## 动手练习

每道练习都要你自己新建一个 `.cpp` 文件，并在 [CMakeLists.txt](CMakeLists.txt) 的末尾照着已有条目的样子登记一个目标。登记的写法是三行：`add_executable` 给出目标名和文件，`add_test` 把它登记为测试，`set_tests_properties` 写上期望的输出。目标名请用 `s03_my_` 开头，避免和已有的重名。

**练习 1（容易）：交换两个整数。** 新建 `address/my_swap.cpp`。写一个函数 `void swap_values(int& a, int& b)`，交换两个参数的值。在 `main` 里准备 `int x{3}; int y{8};`，调用以后打印 `x` 和 `y`。应该看到 `8 3`。然后把两个 `&` 都去掉再运行，应该看到 `3 8`，并能解释原因。

**练习 2（容易）：三个 Page 的销毁顺序。** 新建 `lifetime/my_order.cpp`，把 [scope_object.cpp](lifetime/scope_object.cpp) 里的 `Page` 抄过来。在 `main` 里依次创建 `Page a{1};`，再用一对花括号包住 `Page b{2};`，花括号之后创建 `Page c{3};`，最后打印 `end` 并换行。先在纸上写出你预测的输出，再运行。应该看到第一行是 `open1 open2 close2 open3 end`，第二行是 `close3 close1`。

**练习 3（中等）：把裸指针改成独占指针。** 新建 `owner/my_factory.cpp`，同样使用 `Page`。写一个函数 `std::unique_ptr<Page> open_page(int id)`，函数体只有一句 `return std::make_unique<Page>(id);`。在 `main` 里调用 `open_page(5)`，把结果存进 `auto page`，打印 `page->id`，最后打印 `end` 并换行。应该看到第一行是 `open5 5 end`，第二行是 `close5`。整个文件里不应该出现 `new` 和 `delete`。

**练习 4（中等）：接管和借用。** 在练习 3 的文件里再加两个函数。`void show(const Page& page)` 打印 `show` 加上编号；`void archive(std::unique_ptr<Page> page)` 打印 `archive` 加上编号。在 `main` 里先调用 `show`，再调用 `archive`，再打印 `page == nullptr` 的结果，最后打印 `end` 并换行。应该看到 `open5 show5 archive5 close5 1 end`。请说出 `close5` 为什么出现在 `1` 的前面。

**练习 5（较难）：亲手制造并修好一个悬空视图。** 新建 `view/my_stale.cpp`。创建 `std::vector<int> ids{1, 2, 3};`，用 `std::span<const int> view{ids};` 做一个视图，接着用循环调用 100 次 `ids.push_back(0);`，最后打印 `view[0]`。用下面的命令在检查器下编译运行，应该看到 `heap-use-after-free`。

```bash
clang++ -std=c++20 -g -fsanitize=address 03-memory/view/my_stale.cpp -o /tmp/my_stale && /tmp/my_stale
```

然后修好它：把创建视图的那一行挪到循环之后。再运行应该看到 `1`，检查器不再报告。这个程序在修好之前是错的，所以修好以后再登记测试。

## 自测题

不看讲义回答下面的问题，答得出来才算学会。

**问题 1：** 下面的代码打印什么？

```cpp
int a{1};
int b{2};
int* p = &a;
int* q = p;
*q = 5;
q = &b;
*q = 7;
std::cout << a << ' ' << b << ' ' << *p << '\n';
```

<details>
<summary>查看答案</summary>

打印 `5 7 5`。`q = p` 之后两个指针都指向 `a`，`*q = 5` 把 `a` 改成 5。`q = &b` 只改了 `q` 自己，`p` 仍指向 `a`。`*q = 7` 把 `b` 改成 7。最后 `*p` 读的是 `a`，所以是 5。

</details>

**问题 2：** `new Page{1}` 做了哪两件事？`delete raw` 做了哪两件事？各自的先后顺序是什么？

<details>
<summary>查看答案</summary>

`new` 先在堆上分配一块空间，再在这块空间上执行构造函数。`delete` 先执行析构函数，再把空间还给堆。两者的顺序正好相反。

</details>

**问题 3：** `std::unique_ptr<Page> owner` 离开作用域时，堆上的 `Page` 为什么会被释放？是谁执行了 `delete`？

<details>
<summary>查看答案</summary>

`owner` 本身是栈上的一个对象，它里面保存着 `Page` 的地址。它离开作用域时，它自己的析构函数会自动执行，而这个析构函数里对保存的地址执行了 `delete`。所以执行 `delete` 的是独占指针的析构函数，触发它的是 `owner` 所在作用域的右花括号。

</details>

**问题 4：** 有四个函数，形参分别是 `const Page* p`、`const Page& p`、`std::unique_ptr<Page> p`、`const std::shared_ptr<Page>& p`。调用它们之后，哪一个会让调用方手里的智能指针变空？哪些不会改变任何计数？

<details>
<summary>查看答案</summary>

只有第三个 `std::unique_ptr<Page> p` 会让调用方的独占指针变空，因为调用时必须写 `std::move` 把所有权交进去。其余三个都是借用。第四个按只读引用接收共享指针，形参只是调用方那个共享指针的别名，计数不变。

</details>

**问题 5：** 一个 `std::span<const float>` 是从某个 `std::vector<float>` 得到的。之后对这个 `vector` 做下面哪些操作，可能让视图失效：修改某个已有元素的值、调用 `push_back`、`vector` 离开作用域销毁？为什么？

<details>
<summary>查看答案</summary>

修改已有元素的值不会让视图失效，元素还在原来的地址。`push_back` 可能让视图失效，因为容量不够时 `vector` 会申请新内存、把元素搬过去并释放旧内存，视图记的还是旧地址。`vector` 销毁一定让视图失效，因为数据已经释放。视图只记起点和长度，不拥有数据，数据搬走或消失时没有人通知它。

</details>

下一章请打开[类、对象与接口](../04-classes/README.md)。
