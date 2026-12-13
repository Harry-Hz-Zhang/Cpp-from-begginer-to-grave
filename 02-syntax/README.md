# 第 2 章　怎样读懂一个 C++ 小程序？

这一章从打印一行字开始，接着让程序从三个距离中找出最小值，再试着把行号存进一个整数。学完以后，你应该能读懂 50 行以内、只用到变量、条件、循环和函数的 C++ 程序，并且能自己写一个「读入两个数，打印它们的和」的小程序。

这一章的内容比较多，所以讲义拆成了六篇。这一页是目录，请按下面的顺序读。

| 顺序 | 讲义 | 这一篇回答什么问题？ | 第一遍怎么读？ |
| --- | --- | --- | --- |
| 1 | [值与类型](1-values.md) | 变量是什么？类型为什么重要？怎样从键盘读入？四种类型转换各做什么？ | 必读。 |
| 2 | [条件、循环与数组](2-flow.md) | 程序怎样选择下一条语句？怎样跟着下标读一轮循环？ | 必读。 |
| 3 | [函数](3-functions.md) | 参数从哪里来，结果到哪里去？`static`、`[[nodiscard]]`、`constexpr` 写在函数上是什么意思？ | 必读。 |
| 4 | [符号速查](4-symbols.md) | `::`、`&`、`*`、`&&`、尖括号在不同位置分别是什么意思？ | 先读一遍，以后随时回来查。 |
| 5 | [位运算](5-bits.md) | 怎样用一个整数记录多行是否可见？ | 第一遍可以跳过。 |
| 6 | [读真实工程、小结、练习和自测](6-summary.md) | 学完这一章应该会什么？ | 小结和自测必读。 |

## 开始之前要知道的四件事

**每个示例都是一个独立的小程序。** 下面表格里的「运行目标」就是它在 CLion 右上角下拉框里的名字。打开源文件，点击 `main` 左边的绿色三角，也能直接运行它。

**讲义里的「改一处」实验，做完以后请把代码改回原样。** 每个示例都有一条自动测试，按原来的输出逐字核对，不改回去测试就会失败。最省事的办法是按 `⌘Z` 撤销，或者在 CLion 里右键文件，选择「本地历史记录」，一次还原到修改之前。这句提醒全章只说这一次。

**想自己加一个练习文件怎么办？** 新建的 `.cpp` 文件不会自动出现在下拉框里，你要告诉构建工具「用这个文件做一个程序」。做法是在本章的 [CMakeLists.txt](CMakeLists.txt) 末尾加三行，第 1 章的[动手练习](../01-clion/workshop.md)第 3 步有完整的图文说明。假设你在 `02-syntax/values/` 下新建了 `my_try.cpp`，三行是这样的。

```cmake
add_executable(s02_my_try values/my_try.cpp)
add_test(NAME s02_my_try COMMAND s02_my_try)
set_tests_properties(s02_my_try PROPERTIES PASS_REGULAR_EXPRESSION "^你期望的输出\n$")
```

第一行让构建工具用这个源文件做出一个叫 `s02_my_try` 的程序。第二行登记一次自动检查。第三行写出检查标准。只想运行、不想登记检查时，只写第一行也可以。加完以后点击编辑器顶部的「重新加载 CMake 项目」，新名字就会出现在下拉框里。章末的每道动手练习都要这样做一遍。

**讲义会提到两个真实的数据库工程。** Hector 和 Infinity 是两个开源的向量数据库，本课的最终目标是读懂它们的源码。讲义里标着「📝 工程经验」的段落会告诉你，眼前这个小知识点在真实工程里是怎样用的。你现在手边没有这两个仓库也没关系，这些段落读个大意就够了。

## 第一遍只读五行

在 CLion 中打开 [hello.cpp](values/hello.cpp)，点击 `main` 左边的绿色三角，选择运行 `s02_hello`。

```cpp
#include <iostream>  // 这份头文件提供标准输出工具 std::cout。

int main() {
    std::cout << "Rows: " << 3 << '\n';
    return 0;
}
```

预期输出是 `Rows: 3`。下面一行一行地读。

`#include <iostream>` 让编译器读到标准输入输出工具的声明。尖括号里是头文件的名字。从 `//` 开始到行尾的文字是给人看的注释，编译器会跳过它。

`int main()` 说明这个函数叫 `main`，这次不接收参数，结束时会交回一个整数。花括号包住函数要做的事。操作系统启动程序以后，最先执行的就是 `main` 里的第一条语句。你会看到本课很多例子都有自己的 `main`，这是因为构建清单把每个文件分别做成了一个独立的程序。

`std::cout << "Rows: " << 3 << '\n';` 把三样东西依次送给标准输出。这里的 `std` 是标准库的命名空间，可以理解为放着一组名字的范围。两个冒号 `::` 告诉编译器到 `std` 这个范围里去找 `cout`。双引号里的文字会原样输出，数字按数值打印，最后的 `'\n'` 是一个换行字符。分号结束这条语句。

`return 0;` 让程序把 0 作为退出代码交给运行环境，0 表示正常结束。控制台不会因此多打印一个 0。走到 `main` 最后的右花括号也有同样的效果，所以后面的例子常常省略这一句。其他需要返回数值的普通函数仍然要写清楚返回什么。

**改一处，先猜结果，再运行。** 把代码里的 3 改成 5。输出应该变成 `Rows: 5`。

## 示例目录

第一次学习时，先练第 1 篇的前五个程序，弄清楚一行代码怎样创建变量或者修改值。想看到每一步时，可以用第 1 章教的断点方法，让程序停在你关心的语句上。

### 第 1 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [values/hello.cpp](values/hello.cpp) | `s02_hello` | 程序从哪一行开始执行？ | `Rows: 3` |
| [values/type_matters.cpp](values/type_matters.cpp) | `s02_type_matters` | 同样是 7 除以 2，为什么类型不同结果就不同？ | `3 3.5 4 8` |
| [values/variables.cpp](values/variables.cpp) | `s02_variables` | 一次写入会改变哪个变量？ | `4 1.5 1 A` |
| [values/initialize.cpp](values/initialize.cpp) | `s02_initialize` | 初始化和赋值分别发生在哪一行？ | `0 3 5` |
| [values/scope.cpp](values/scope.cpp) | `s02_scope` | 内层花括号结束后，哪个名字还能用？ | `2 5 2` |
| [values/deduction.cpp](values/deduction.cpp) | `s02_deduction` | `auto` 能让一个变量随时换类型吗？ | `3 3.5` |
| [values/division.cpp](values/division.cpp) | `s02_division` | 为什么 3 除以 2 只得到了 1？ | `1 1 1.5` |
| [values/conversion.cpp](values/conversion.cpp) | `s02_conversion` | 把小数转换成整数，会四舍五入吗？ | `3 -3 3.75` |
| [values/narrowing.cpp](values/narrowing.cpp) | `s02_narrowing` | 编译器什么时候悄悄替我转换类型？ | `3 1.5 3` |
| [values/casts.cpp](values/casts.cpp) | `s02_casts` | 三种转换写法各做什么？ | `3 9 DCBA` |
| [values/unsigned_count.cpp](values/unsigned_count.cpp) | `s02_unsigned_count` | 为什么 0 减一会变成大数？ | `255 0` |
| [values/row_id.cpp](values/row_id.cpp) | `s02_row_id` | 行号为什么要单独取名字？ | `row=7 bits=32` |
| [values/text.cpp](values/text.cpp) | `s02_text` | 字符串和单个字符有什么区别？ | `row7 4 r` |
| [values/characters.cpp](values/characters.cpp) | `s02_characters` | 字符串末尾为什么还要多一个位置？ | `2 3 1` |
| [values/input_sum.cpp](values/input_sum.cpp) | `s02_input_sum` | 怎样从键盘读入两个数？ | 输入 `3 4` 时是 `two numbers: sum=7` |
| [values/input_line.cpp](values/input_line.cpp) | `s02_input_line` | 读一个词和读一整行有什么区别？ | 输入 `top k results` 时是 `[top] [ k results]` |

### 第 2 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [values/precedence.cpp](values/precedence.cpp) | `s02_precedence` | 同样的三个数，为什么圆括号会改变结果？ | `11 15` |
| [flow/filter.cpp](flow/filter.cpp) | `s02_filter` | 哪些行可以出现在结果中？ | `include` |
| [flow/short_circuit.cpp](flow/short_circuit.cpp) | `s02_short_circuit` | 条件右边的函数一定会执行吗？ | `skip` |
| [flow/if_init.cpp](flow/if_init.cpp) | `s02_if_init` | `if` 的圆括号里出现分号是什么意思？ | `found 2 missing` |
| [flow/metric.cpp](flow/metric.cpp) | `s02_metric` | 怎样给一组固定选项取名字？ | `squared distance` |
| [flow/enum_plain.cpp](flow/enum_plain.cpp) | `s02_enum_plain` | `enum` 和 `enum class` 差在哪里？ | `1 7 1 1` |
| [flow/counter.cpp](flow/counter.cpp) | `s02_counter` | `i++` 和 `++i` 交给下一步的数是几？ | `2 3 4 4` |
| [flow/coordinates.cpp](flow/coordinates.cpp) | `s02_coordinates` | 怎样依次取出数组里的三个数？ | `0=2 1=4 2=6` |
| [flow/nearest.cpp](flow/nearest.cpp) | `s02_nearest` | 每一轮都要记住什么？ | `best=2` |
| [flow/matrix.cpp](flow/matrix.cpp) | `s02_matrix` | 两行各有三个数，总和放在哪里算？ | `6 15` |
| [flow/scan.cpp](flow/scan.cpp) | `s02_scan` | 怎样跳过一行，又怎样提前结束？ | `0 2` |
| [flow/do_while.cpp](flow/do_while.cpp) | `s02_do_while` | 一开始条件为假，循环也会执行吗？ | `0 1` |

### 第 3 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [functions/square.cpp](functions/square.cpp) | `s02_square` | 调用函数时，参数从哪来，结果到哪去？ | `25` |
| [functions/early_return.cpp](functions/early_return.cpp) | `s02_early_return` | 找到了第一条，为什么后面的行就不用再读了？ | `1 -1` |
| [functions/overload.cpp](functions/overload.cpp) | `s02_overload` | 同名函数是怎么区分的？ | `one row: 3 two rows: 3 4` |
| [functions/defaults.cpp](functions/defaults.cpp) | `s02_defaults` | 调用方可以省略哪个参数？ | `10 3` |
| [functions/recursion.cpp](functions/recursion.cpp) | `s02_recursion` | 函数可以调用自己吗？ | `10` |
| [functions/fn_pointer.cpp](functions/fn_pointer.cpp) | `s02_fn_pointer` | 怎样把「用哪个函数来算」当成参数？ | `7 12` |
| [functions/global_scope.cpp](functions/global_scope.cpp) | `s02_global_scope` | 开头的两个冒号是什么意思？ | `engine global` |
| [functions/static_kinds.cpp](functions/static_kinds.cpp) | `s02_static_kinds` | `static` 写在三个位置各是什么意思？ | `10 3 4` |
| [values/constexpr_fn.cpp](values/constexpr_fn.cpp) | `s02_constexpr_fn` | `constexpr` 函数和 `consteval` 函数差在哪里？ | `9 16 8` |
| [functions/nodiscard.cpp](functions/nodiscard.cpp) | `s02_nodiscard` | 双方括号 `[[nodiscard]]` 起什么作用？ | `1` |

### 第 4 篇和第 5 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [symbols/same_symbol.cpp](symbols/same_symbol.cpp) | `s02_same_symbol` | 同一个符号在不同位置为什么意思不同？ | `4 1 1 0` |
| [symbols/peek_ahead.cpp](symbols/peek_ahead.cpp) | `s02_peek_ahead` | 后面才细讲的 `*`、`&`、`->` 长什么样？ | `16 3 3` |
| [bits/bitmap.cpp](bits/bitmap.cpp) | `s02_bitmap` | 怎样用一个整数记录多行是否可见？（选读） | `8 1 0` |
| [bits/pack.cpp](bits/pack.cpp) | `s02_pack` | 怎样在一个整数里保存段号和段内行号？（选读） | `2 7` |
| [bits/xor.cpp](bits/xor.cpp) | `s02_xor` | 按位异或怎样算？（选读） | `6 0 5` |
| [bits/wide_shift.cpp](bits/wide_shift.cpp) | `s02_wide_shift` | 为什么不能直接写 `1 << 40`？（选读） | `1099511627776 1 255` |

读完这一页，请打开[第 1 篇：值与类型](1-values.md)。
