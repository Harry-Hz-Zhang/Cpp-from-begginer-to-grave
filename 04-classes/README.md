# 第 4 章　怎样把行号和距离放进同一个对象？

一次搜索返回的结果里通常有两样东西：你找到了哪一行，这一行离查询向量有多远。把这两样东西捆在一起、给它起个名字、再规定可以对它做哪些操作，就是这一章要学的**类**。

上一章为了让「销毁」看得见，提前借用过构造函数和析构函数。这一章把它们正式讲完，并且回答上一章留下的问题：一个类如果自己管理着一块内存，复制它、移动它、销毁它的时候，分别应该发生什么？读懂这一点，才能读懂 Infinity 的 `BufferHandle`。

这一章的讲义拆成了四篇，这一页是目录。

| 顺序 | 讲义 | 这一篇回答什么问题？ | 第一遍怎么读？ |
| --- | --- | --- | --- |
| 1 | [把数据和操作放在一起](1-data.md) | 类、对象、成员各指什么？构造函数怎样初始化成员？成员函数怎样知道自己在操作哪个对象？一个类怎样拆成头文件和源文件？ | 必读。 |
| 2 | [对象的一生：构造、拷贝、移动和析构](2-lifetime.md) | 类自己管理内存时，默认的拷贝为什么会出事？深拷贝和移动各怎么写？三法则、五法则、零法则是什么？ | 必读，本章的重点。 |
| 3 | [继承和多态](3-polymorphism.md) | 同一句函数调用为什么能执行不同的算法？为什么多态必须通过指针或引用？ | 必读。 |
| 4 | [读真实工程、小结、练习和自测](4-summary.md) | 带着本章的知识读 `BufferHandle`。学完应该会什么？ | 小结和自测必读。 |

讲义里的「改一处」实验，做完以后请把代码改回原样，因为每个示例都有一条自动测试按原来的输出核对。这句提醒全章只说这一次。每个示例独立编译，即使两个文件里有同名的类，它们也互不相干，请分别阅读。

## 先看一眼最简单的类

打开 [hit.cpp](data/hit.cpp)，运行 `s04_hit`。

```cpp
// struct 把属于同一个结果的两项数据放在一起。末尾有分号。
struct Hit {
    int row;
    float distance;
};

Hit search() {
    return Hit{.row = 7, .distance = 4};
}

int main() {
    Hit result = search();
    std::cout << "row=" << result.row << " distance=" << result.distance << '\n';
}
```

`struct Hit` 定义了一种新类型，说明每条结果都包含整数行号和浮点距离。函数 `search` 的返回类型是 `Hit`，所以它一次就能把两样东西一起交回来。运行到 `Hit result = search();` 时，`result` 就是一个具体的对象，写 `result.row` 可以单独读出它的行号。输出是 `row=7 distance=4`。

## 示例目录

第一遍先读到 `s04_method`，能在纸上区分两个对象的成员就够了。第二遍读第 2 篇，这是本章最重要的部分。最后再读继承与接口。

### 第 1 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [data/hit.cpp](data/hit.cpp) | `s04_hit` | 怎样把行号和距离一起返回？ | `row=7 distance=4` |
| [data/member_pointer.cpp](data/member_pointer.cpp) | `s04_member_pointer` | 对象名后写点号，指针后写什么？ | `7 8 8` |
| [data/layout.cpp](data/layout.cpp) | `s04_layout` | 两个成员加起来是五个字节，整个对象也占五个字节吗？ | `offset=4 alignment=4 bytes=8` |
| [data/union_value.cpp](data/union_value.cpp) | `s04_union_value` | 两个字段能共用一段存储空间吗？（选读） | `7 1.5` |
| [data/constructor.cpp](data/constructor.cpp) | `s04_constructor` | 创建对象时，谁给它的成员赋初值？ | `3 5` |
| [data/default_constructor.cpp](data/default_constructor.cpp) | `s04_default_constructor` | 没写参数时，成员从哪里得到初值？ | `10 3` |
| [data/delegate.cpp](data/delegate.cpp) | `s04_delegate` | 两个构造函数怎样共用一套初始化步骤？ | `0 5` |
| [data/method.cpp](data/method.cpp) | `s04_method` | 同一个成员函数怎么知道要修改哪个对象？ | `2 1` |
| [data/this_ref.cpp](data/this_ref.cpp) | `s04_this_ref` | 为什么一次调用的结果还能接着调用 add？ | `5 1` |
| [data/static_member.cpp](data/static_member.cpp) | `s04_static_member` | 哪些数据每个对象一份，哪些只存一份？ | `1 2 2` |
| [data/const_method.cpp](data/const_method.cpp) | `s04_const_method` | 同名同参数，编译器怎么知道该用哪个版本？ | `7 9` |
| [data/mutable_member.cpp](data/mutable_member.cpp) | `s04_mutable_member` | 只读函数能记录自己被调用了几次吗？ | `7 7 2` |
| [data/friend_access.cpp](data/friend_access.cpp) | `s04_friend_access` | 怎么只让一个指定的类访问私有成员？ | `7` |
| [data/comparison.cpp](data/comparison.cpp) | `s04_comparison` | 两个行号都由两部分组成，怎么比较它们是否相等？ | `1 0` |
| [data/less_than.cpp](data/less_than.cpp) | `s04_less_than` | 怎样让自己的类型也能用小于号比较？ | `1 0 0` |
| [data/split/](data/split/main.cpp) 下的三个文件 | `s04_split` | 一个类怎样拆成头文件和源文件？ | `2` |

### 第 2 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [lifetime/destructor.cpp](lifetime/destructor.cpp) | `s04_destructor` | 对象什么时候自动清理？ | `open1 open2 close2 close1` |
| [lifetime/file_guard.cpp](lifetime/file_guard.cpp) | `s04_file_guard` | 函数有好几个出口时，怎样保证每个出口都关闭文件？ | `open close -1 open close 0 open close 2` |
| [lifetime/copy.cpp](lifetime/copy.cpp) | `s04_copy` | 拷贝构造和拷贝赋值有什么区别？ | `7 8 9` |
| [errors/shallow_copy.cpp](errors/shallow_copy.cpp) | `s04_bad_shallow_copy` | **故意写错**：自己管理内存的类用默认拷贝会怎样？ | `9 9 1`，然后报告 `double-free` |
| [lifetime/deep_copy.cpp](lifetime/deep_copy.cpp) | `s04_deep_copy` | 怎样手写拷贝，让两个对象各有一块内存？ | `1 9 0` |
| [lifetime/move_buffer.cpp](lifetime/move_buffer.cpp) | `s04_move_buffer` | 移动构造和移动赋值里到底写了什么？ | `1 1 1 1 1` |
| [lifetime/rule_of_zero.cpp](lifetime/rule_of_zero.cpp) | `s04_rule_of_zero` | 把内存交给 `vector` 成员以后，还需要手写什么？ | `1 9 0 1` |
| [lifetime/special.cpp](lifetime/special.cpp) | `s04_special` | 创建和赋值时，究竟调用了哪一个函数？ | `copy assign move replace` |
| [lifetime/rvalue_binding.cpp](lifetime/rvalue_binding.cpp) | `s04_rvalue_binding` | 一个 `&` 和两个 `&` 的引用各能接住什么？ | `left right right left` |
| [lifetime/noexcept_grow.cpp](lifetime/noexcept_grow.cpp) | `s04_noexcept_grow` | 移动构造不写 `noexcept` 会怎样？ | `grow: move move` |
| [lifetime/return_value.cpp](lifetime/return_value.cpp) | `s04_return_value` | 按值返回一个局部对象，拷贝了几次？ | `make end` |
| [lifetime/no_copy.cpp](lifetime/no_copy.cpp) | `s04_no_copy` | 类怎样明确禁止复制？ | `1 0 0` |
| [lifetime/move.cpp](lifetime/move.cpp) | `s04_move` | 成员是独占指针的类，能复制吗，能移动吗？ | `1 1 7` |
| [lifetime/handle.cpp](lifetime/handle.cpp) | `s04_handle` | 拷贝和移动会让同一页多出几个使用者？ | `1 2 2 1` |

### 第 3 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [polymorphism/protected_access.cpp](polymorphism/protected_access.cpp) | `s04_protected_access` | 派生类能直接使用基类的哪些成员？ | `5` |
| [polymorphism/base_init.cpp](polymorphism/base_init.cpp) | `s04_base_init` | 派生类怎样把参数交给基类的构造函数？ | `base:scan scan:3 ~scan ~base` |
| [polymorphism/interface.cpp](polymorphism/interface.cpp) | `s04_interface` | 只有一个调用点，为什么会得到两个结果？ | `9 6` |
| [polymorphism/slicing.cpp](polymorphism/slicing.cpp) | `s04_slicing` | 按值传派生类对象，派生类的部分去了哪里？ | `base scan` |
| [polymorphism/vptr_size.cpp](polymorphism/vptr_size.cpp) | `s04_vptr_size` | 有虚函数的对象里多出了什么？ | `4 16 8` |
| [polymorphism/virtual_destructor.cpp](polymorphism/virtual_destructor.cpp) | `s04_virtual_destructor` | 用基类指针管理对象时，哪个析构函数先执行？ | `scan base` |
| [polymorphism/factory.cpp](polymorphism/factory.cpp) | `s04_factory` | 调用者可以只知道接口吗？ | `scan` |
| [polymorphism/composition.cpp](polymorphism/composition.cpp) | `s04_composition` | 一个操作怎样持有另一个操作？ | `scan filter` |

准备好以后，请从[第 1 篇　把数据和操作放在一起](1-data.md)开始。
