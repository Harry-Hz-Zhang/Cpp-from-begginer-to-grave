# 第 2 章第 4 篇　符号速查

C++ 的符号数量有限，要表达的意思却很多，所以同一个符号在不同的位置常常有完全不同的含义。读代码时遇到看不懂的符号，先问两个问题：**它出现在声明里，还是出现在计算式里？它的左边和右边各是什么？**

这一篇先用一个示例复习本章已经学过的符号，再让你提前认一认后面几章才细讲的符号，最后是一张可以随时回来查的总表。表里标着第 3、4、5、6 章的行，现在看不懂是正常的，学到那里再回来对照。

## 本章已经学过的符号

运行 `s02_same_symbol`，它对应 [same_symbol.cpp](symbols/same_symbol.cpp)。

```cpp
enum class Metric { L2, InnerProduct };

int main() {
    int flags = 1 << 2;                 // 左边是整数：<< 是左移，得到 4。
    std::cout << flags << ' ';          // 左边是输出流：<< 是输出。

    bool both = (flags & 4) != 0 && flags < 8;   // 一个 & 是按位与，两个 & 是逻辑与。
    std::cout << both << ' ';

    double ratio = static_cast<double>(flags) / 8;   // 尖括号包住一个类型。
    std::cout << ratio * 2 << ' ';      // 两个数之间的 * 是乘法。

    Metric metric = Metric::InnerProduct;            // :: 左边是枚举类型。
    std::cout << (metric == Metric::L2) << '\n';     // std::cout 的 :: 左边是命名空间。
}
```

预期输出是 `4 1 1 0`。

这十几行里，`<<` 出现了两种意思，`&` 和 `&&` 是两个不同的运算符，`<` 既当过小于号又当过尖括号的左半边，`::` 的左边一次是枚举、一次是命名空间。逐个看它们是怎样区分的。

- **`<<`**：左边是整数时，它把这个整数的二进制位向左移动，`1 << 2` 是把 1 左移两位得到 4。左边是 `std::cout` 这样的输出流时，它把右边的值送去输出。移位属于位运算，[下一篇](5-bits.md)细讲。
- **`&` 和 `&&`**：一个 `&` 夹在两个整数之间是按位与，逐个二进制位地比较。两个 `&` 夹在两个条件之间是逻辑与，表示「并且」。
- **`<` 和 `>`**：夹在两个值之间是比较大小。紧跟在 `static_cast` 这类名字后面、成对出现、里面包着一个类型时，是尖括号。
- **`::`**：左边是命名空间时，表示到这个命名空间里找名字。左边是枚举类型时，表示取这个枚举的一个选项。左边什么都没有时，表示到全局范围里找，上一篇的 `global_scope.cpp` 练过。

`(flags & 4) != 0` 里的圆括号不能省。`!=` 的优先级比 `&` 高，如果写成 `flags & 4 != 0`，程序会先算 `4 != 0` 得到真，再拿 `flags` 和这个真假值做按位与，结果就不是你想要的了。

## 提前认一认后面的符号

下面这个示例用到了第 3 章的指针和引用。现在不要求你会写，只要求你看到这些符号时知道它们大概是什么、去哪一章找。运行 `s02_peek_ahead`，它对应 [peek_ahead.cpp](symbols/peek_ahead.cpp)。

```cpp
int row{7};
int* address = &row;    // 声明里的 * 表示指针；表达式里变量前面的 & 表示取地址。
int& alias = row;       // 声明里的 & 表示引用，alias 是 row 的另一个名字。
*address = 8;           // 表达式里指针前面的 * 表示「到那个地址去」，这里改的是 row。
alias = alias * 2;      // 两个数之间的 * 仍然是乘法。row 现在是 16。

std::string name{"row"};
std::string* where = &name;
std::cout << row << ' ' << name.size() << ' ' << where->size() << '\n';
```

预期输出是 `16 3 3`。

内存里的每个变量都有一个位置，叫地址。**指针**是专门用来保存地址的变量，**引用**是给已有变量起的另一个名字。这段代码里 `*` 出现了三种意思，`&` 出现了两种意思。

| 这一行 | 符号在哪里？ | 表示什么？ |
| --- | --- | --- |
| `int* address` | 声明里，跟在类型后面 | `address` 是一个指针，里面存的是某个 `int` 的地址。 |
| `= &row` | 计算式里，在变量前面 | 取出 `row` 的地址。 |
| `int& alias` | 声明里，跟在类型后面 | `alias` 是一个引用，它就是 `row` 的另一个名字。 |
| `*address = 8` | 计算式里，在指针前面 | 到 `address` 保存的地址去，把那里的值改成 8。 |
| `alias * 2` | 计算式里，在两个数中间 | 乘法。 |

最后一行比较了点号和箭头。`name` 是一个字符串对象，用点号调用它的成员函数：`name.size()`。`where` 是指向这个字符串的指针，要用箭头：`where->size()`。两句问的是同一个字符串的长度，所以都得到 3。规则只有一条：**左边是对象用点号，左边是指针用箭头。**

## 总表：看到这个写法，去哪里找？

| 你看到的写法 | 它出现在哪里？ | 这里表示什么？ | 在哪个示例里练？ |
| --- | --- | --- | --- |
| `std::cout` | 命名空间名后面 | 到这个命名空间里找名字。 | 本章 [hello.cpp](values/hello.cpp) |
| `Metric::InnerProduct` | 枚举类型名后面 | 这个枚举的一个选项。 | 本章 [metric.cpp](flow/metric.cpp) |
| `::name()` | 最前面，左边什么都没有 | 到全局范围里找这个名字。 | 本章 [global_scope.cpp](functions/global_scope.cpp) |
| `void Index::add()` | 类名后面，出现在函数定义里 | 这个函数是该类的成员。 | 第 4 章 [method.cpp](../04-classes/data/method.cpp) |
| `Page::created()` | 类名后面，出现在调用里 | 调用静态成员函数，不需要对象。 | 第 4 章 [static_member.cpp](../04-classes/data/static_member.cpp) |
| `Container::value_type` | 模板参数后面 | 取这个类型内部定义的另一个类型。 | 第 6 章 [member_type.cpp](../06-generic/templates/member_type.cpp) |
| `name.size()` | 对象后面 | 访问这个对象的成员。 | 本章 [text.cpp](values/text.cpp) |
| `where->size()` | 指针后面 | 访问指针所指对象的成员。 | 第 4 章 [member_pointer.cpp](../04-classes/data/member_pointer.cpp) |
| `a * b` | 两个数之间 | 乘法。 | 本章 [precedence.cpp](values/precedence.cpp) |
| `int* p` | 声明里的类型后面 | 指针。 | 第 3 章 [pointer.cpp](../03-memory/address/pointer.cpp) |
| `*p` | 计算式里，指针或迭代器前面 | 取出它指向的对象。 | 第 3 章 [rebind.cpp](../03-memory/address/rebind.cpp)、第 5 章 [iterator.cpp](../05-standard/traversal/iterator.cpp) |
| `a & b` | 两个整数之间 | 按位与。 | 本章 [bitmap.cpp](bits/bitmap.cpp) |
| `&row` | 计算式里，变量前面 | 取地址。 | 第 3 章 [pointer.cpp](../03-memory/address/pointer.cpp) |
| `int& alias` | 声明里的类型后面 | 引用，给已有对象起另一个名字。 | 第 3 章 [reference.cpp](../03-memory/address/reference.cpp) |
| `[&]` 或者 `[&limit]` | lambda 的方括号里 | 按引用捕获外面的变量。 | 第 5 章 [predicate.cpp](../05-standard/algorithm/predicate.cpp) |
| `a && b` | 两个条件之间 | 逻辑与，左边为假就不算右边。 | 本章 [short_circuit.cpp](flow/short_circuit.cpp) |
| `Page&& other` | 形参的类型后面，类型是确定的 | 右值引用，只接受临时对象或者 `std::move` 的结果。 | 第 4 章 [rvalue_binding.cpp](../04-classes/lifetime/rvalue_binding.cpp) |
| `T&& value`，并且 `T` 是这个函数自己的模板参数 | 函数模板的形参 | 转发引用，左值和右值都能接。 | 第 6 章 [forward.cpp](../06-generic/templates/forward.cpp) |
| `take() &&` | 成员函数的参数括号后面 | 只允许在右值对象上调用这个成员函数。 | 第 6 章 [consume.cpp](../06-generic/templates/consume.cpp) |
| `const int& value() const` | 成员函数的参数括号后面 | 这个成员函数承诺不修改对象。 | 第 4 章 [const_method.cpp](../04-classes/data/const_method.cpp) |
| `const int* const p` | 一个声明里有两个 `const` | 星号左边的 `const` 管指向的值，星号右边的 `const` 管指针自己。 | 第 3 章 [locked.cpp](../03-memory/address/locked.cpp) |
| `std::vector<std::optional<int>>` | 尖括号套尖括号 | 从最里面往外读：整数，可以为空的整数，一列这样的值。 | 第 6 章 [grades.cpp](../06-generic/values/grades.cpp) |
| `1 << 3` | 左边是整数 | 把二进制位左移。 | 本章 [bitmap.cpp](bits/bitmap.cpp) |
| `std::cout << x` | 左边是输出流 | 输出。 | 本章 [hello.cpp](values/hello.cpp) |
| `[[nodiscard]]` | 函数或变量声明的最前面，两层方括号 | 属性，给编译器的附加说明。 | 本章 [nodiscard.cpp](functions/nodiscard.cpp) |

表里最容易混的是 `&&` 的四行。区分的办法是看位置：夹在两个条件中间是逻辑与；跟在一个确定的类型后面是右值引用；跟在函数模板自己的模板参数后面是转发引用；跟在成员函数的圆括号后面是对调用对象的限制。后三种分别在第 4 章第 2 篇和第 6 章讲。

> 📝 **工程经验**：真实代码里这些符号经常挤在同一行，读的时候要一个一个拆。Infinity 的阻塞队列（`src/common/blocking_queue.cppm`）有两个同名的成员函数，一个是 `bool Enqueue(const T &task)`，一个是 `bool Enqueue(T &&task)`。前一个的 `&` 是引用，后一个的 `&&` 看起来像转发引用，其实是右值引用，因为这里的 `T` 是整个类的模板参数，创建队列时就已经确定，不是这个函数自己的。同一个文件里还有 `full_cv_.wait(lock, [this] { return queue_.size() < capacity_; });`，这一行里的方括号是 lambda，`<` 是小于号。养成「先看位置，再定含义」的习惯，这些行就都能拆开。

下一篇[位运算](5-bits.md)是选读内容。第一遍学习可以直接跳到[第 6 篇](6-summary.md)。
