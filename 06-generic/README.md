# 第 6 章　把看不懂的声明拆开读

假设成绩表里有三个人，第一个人得了 0 分，第二个人还没交卷，第三个人得了 7 分。你会怎样把这三个位置都留下来？

看到 `std::vector<std::optional<int>>` 时，可以从最里面往外读。`int` 代表一个整数。`std::optional<int>` 让一个位置既可以装整数，也可以留空。最外面的动态数组把这些位置排成一列。这样我们就能区分「得了 0 分」和「还没有成绩」，第三个人的成绩也不会挪到第二个位置。

## [先把三个人的成绩真正放进去](values/grades.cpp)

打开 `s06_grades`。第一次读时只看这一句。

```cpp
std::vector<std::optional<int>> grades{0, std::nullopt, 7};
```

左边连续两个大于号分别结束里面和外面的类型。右边大括号中依次写三个元素的初始值。中间的 `std::nullopt` 明确表示这个位置还没有成绩。变量 `grades` 里依然有三个位置。

运行时，循环的每一轮都用 `const auto& grade` 借用其中一个位置。先问 `grade.has_value()`，有成绩时再用 `*grade` 读取里面的整数。这里的星号写起来和指针取值很像，但 `grade` 是一个能表示空值的对象。

| 位置 | 有成绩吗？ | 控制台打印什么？ |
| --- | --- | --- |
| 第一个 | 有，得了零分。 | `score=0` |
| 第二个 | 还没交卷。 | `missing` |
| 第三个 | 有，得了七分。 | `score=7` |

**改一处，先猜结果，再运行。** 把条件临时改成 `if (grade.value_or(0))`。这句话先取分数，没分数时才用 0 代替，接着又用这个数字做真假判断。结果前两行都变成 `missing`。现在能看出哪一个零分被错误地当成缺考了吗？

这一行声明里出现了两层尖括号。第 5 章里你一直在用尖括号，却没有人解释过它从哪里来。这一章就来回答这个问题，然后再学 C++ 怎样表示「可能没有值」「可能是几种类型之一」和「这次调用失败了」。

## 这一章为什么难，应该怎样读？

这是全课坡度最陡的一章。前五章的代码基本上从上往下读就能懂，这一章的代码要「代入」着读：看到 `T` 要在脑子里把它换成一个具体类型，看到宏要在脑子里把它换成展开以后的语句。每一节都会带你做一次这样的代换，请真的拿笔在纸上写一遍，只用眼睛看是学不会的。

讲义分成五篇，这一页是目录。请按顺序读，后面的内容会用到前面的写法。

| 顺序 | 讲义 | 这一篇回答什么问题？ | 第一遍怎么读？ |
| --- | --- | --- | --- |
| 1 | [模板：同一份代码处理不同类型](1-templates.md) | 尖括号里填的是什么？怎样给某种类型单独写一个版本？怎样限制能填进来的类型？ | 前七节必读。类型萃取和 `enable_if` 只要求能读懂。 |
| 2 | [把操作交给别的代码，以及参数包](2-advanced.md) | 函数怎样当参数传？省略号是什么语法？Infinity 那段很长的哈希函数怎样读？ | 前四节必读。参数包理解即可。转发和 CRTP 标了「进阶」，第一遍可以跳过。 |
| 3 | [表示「没有」「几选一」和「成功或失败」的类型](3-values.md) | `optional`、`variant`、`expected` 各自解决什么问题？ | 必读。 |
| 4 | [错误处理：异常、错误码与宏](4-errors.md) | 怎样抛出和接住异常？工程里为什么常用错误码？宏展开以后是什么样子？ | 必读。这一篇读完才能看懂 Hector 和 Infinity 里几乎每个函数的返回方式。 |
| 5 | [读真实工程、小结、练习和自测](5-summary.md) | 学完这一章应该会什么？ | 小结和自测必读。 |

## 开始之前要知道的三件事

**点击带链接的小标题就能打开对应的源文件。** 在 CLion 里点击 `main` 左边的绿色三角，就能单独运行这一小节。先运行原例子，记住正确结果，再做讲义里的实验。

**讲义里的「改一处」实验，做完以后请把代码改回原样，再编译一次。** 本章的测试会逐行核对原来的输出。比如把 `s06_functor` 的上限从 3 调到 5 后，测试仍按原来的上限核对，所以做完要把 5 改回 3。有些实验是故意让编译失败的，读完报错以后同样要改回去。这句提醒全章只说这一次。

**想自己新建练习文件时**，做法和第 2 章相同：在本章的 [CMakeLists.txt](CMakeLists.txt) 末尾加三行，[第 1 章的动手练习](../01-clion/workshop.md)第 3 步有图文说明。

## 示例目录

### 第 1 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [templates/three_times.cpp](templates/three_times.cpp) | `s06_three_times` | 不用模板时，三种类型要写几个函数？ | `9 2.25 6.25 4` |
| [templates/square_of.cpp](templates/square_of.cpp) | `s06_square_of` | 尖括号里填的是什么？ | `9 2.25` |
| [templates/column.cpp](templates/column.cpp) | `s06_column` | 整个类型怎样留出参数？ | `7 cat` |
| [templates/ctad.cpp](templates/ctad.cpp) | `s06_ctad` | 尖括号什么时候可以不写？ | `1.5 3 2 1` |
| [templates/fixed.cpp](templates/fixed.cpp) | `s06_fixed` | 维度能不能也写进类型里？ | `2 3` |
| [templates/specialize.cpp](templates/specialize.cpp) | `s06_specialize` | 怎样给一种类型单独写一个版本？ | `4 3` |
| [templates/hash_specialize.cpp](templates/hash_specialize.cpp) | `s06_hash_specialize` | 怎样让哈希表直接认识自己的结构体？ | `10` |
| [templates/partial_specialize.cpp](templates/partial_specialize.cpp) | `s06_partial_specialize` | 能不能给所有指针单独写一个版本？ | `value pointer vector` |
| [templates/member_type.cpp](templates/member_type.cpp) | `s06_member_type` | 为什么有时 `typename` 写在函数体里？ | `7`、`A` 两行 |
| [templates/dependent_name.cpp](templates/dependent_name.cpp) | `s06_dependent_name` | `typename` 什么时候不能省？ | `7 cat` |
| [templates/dispatch.cpp](templates/dispatch.cpp) | `s06_dispatch` | 编译器什么时候能省下一次判断？ | `5 2` |
| [templates/constraint.cpp](templates/constraint.cpp) | `s06_constraint` | 怎样读懂模板参数的限制？ | `4` |
| [templates/concept_define.cpp](templates/concept_define.cpp) | `s06_concept_define` | 怎样自己定义一个概念？ | `2 3 1 0` |
| [templates/decay.cpp](templates/decay.cpp) | `s06_decay` | 只读引用里面装的是哪种值？ | `1 1` |
| [templates/static_check.cpp](templates/static_check.cpp) | `s06_static_check` | 怎样让编译器替我检查类型？ | `8 0` |
| [templates/enable_if.cpp](templates/enable_if.cpp) | `s06_enable_if` | C++20 之前怎样限制模板参数？ | `10 4 4` |

### 第 2 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [templates/functor.cpp](templates/functor.cpp) | `s06_functor` | 对象后面为什么也能加括号？ | `1 0` |
| [templates/callback.cpp](templates/callback.cpp) | `s06_callback` | 遍历时谁决定每一行要做什么？ | `row=0`、`row=2` 两行 |
| [templates/callable_param.cpp](templates/callable_param.cpp) | `s06_callable_param` | 接收一段操作有哪两种写法？ | `3 7 4 4` |
| [templates/immediate.cpp](templates/immediate.cpp) | `s06_immediate` | 函数刚写完为什么又多一对括号？ | `take=3` |
| [templates/generic_lambda.cpp](templates/generic_lambda.cpp) | `s06_generic_lambda` | lambda 的参数写 `auto` 是什么意思？ | `7 cat 3` |
| [templates/pack.cpp](templates/pack.cpp) | `s06_pack` | 省略号是能直接编译的语法吗？ | `count=3 sum=12`、`count=0 sum=0` 两行 |
| [templates/pack_call.cpp](templates/pack_call.cpp) | `s06_pack_call` | 怎样把一包参数原样传给另一个函数？ | `2 args: 7 cat` |
| [templates/fold_forms.cpp](templates/fold_forms.cpp) | `s06_fold_forms` | 折叠表达式的省略号写在左边和右边有什么不同？ | `3 3` |
| [templates/tuple.cpp](templates/tuple.cpp) | `s06_tuple` | 元组里的值怎样拆成多个实参？ | `books 7` 两行 |
| [templates/mini_hash.cpp](templates/mini_hash.cpp) | `s06_mini_hash` | 怎样给元组算哈希值？ | `10 1` |
| [templates/forward_why.cpp](templates/forward_why.cpp) | `s06_forward_why` | 不转发会多付出什么代价？ | `copy move copy` |
| [templates/forward.cpp](templates/forward.cpp) | `s06_forward` | 临时值传下去为什么成了左值？ | `left`、`left`、`left`、`right` 四行 |
| [templates/consume.cpp](templates/consume.cpp) | `s06_consume` | 成员函数括号后为什么还有两个 `&`？ | `7` |
| [templates/crtp.cpp](templates/crtp.cpp) | `s06_crtp` | 类为什么把自己填进基类的尖括号？ | `5 8 1` |

### 第 3 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [values/grades.cpp](values/grades.cpp) | `s06_grades` | 零分和没交卷怎样区分？ | `score=0`、`missing`、`score=7` 三行 |
| [values/missing.cpp](values/missing.cpp) | `s06_missing` | 第 0 行与查不到是一回事吗？ | `0 -1` |
| [values/optional_return.cpp](values/optional_return.cpp) | `s06_optional_return` | 查找函数怎样说「没找到」？ | `found 0 missing` |
| [values/cell.cpp](values/cell.cpp) | `s06_cell` | 同一个单元格怎样装不同类型？ | `7 cat` |
| [values/alternatives.cpp](values/alternatives.cpp) | `s06_alternatives` | 已经知道类型，还需要写访问函数吗？ | `7`、`0`、`cat` 三行 |
| [values/get_if.cpp](values/get_if.cpp) | `s06_get_if` | 不确定类型时怎样安全地取值？ | `cat not int 1` |
| [values/result.cpp](values/result.cpp) | `s06_result` | 怎样让返回值要么是结果、要么是错误？ | `dim=768 error=empty text` |
| [values/bind_struct.cpp](values/bind_struct.cpp) | `s06_bind_struct` | 怎样一次把几个成员拆成几个变量？ | `7 0.5 3 1` |
| [values/trailing_return.cpp](values/trailing_return.cpp) | `s06_trailing_return` | 返回类型为什么写在箭头后面？ | `7 3 8` |
| [values/spaceship.cpp](values/spaceship.cpp) | `s06_spaceship` | 六个比较运算符能不能只写一行？ | `100 1` |

### 第 4 篇的示例

| 文件 | 运行目标 | 问题 | 输出 |
| --- | --- | --- | --- |
| [errors/throw_catch.cpp](errors/throw_catch.cpp) | `s06_throw_catch` | 怎样抛出异常，怎样按类型接住？ | `8 invalid: dim must be positive \| other: dim too large` |
| [values/unwind.cpp](values/unwind.cpp) | `s06_unwind` | 抛出异常之后，局部对象何时销毁？ | `release caught` |
| [errors/own_exception.cpp](errors/own_exception.cpp) | `s06_own_exception` | 怎样定义自己的异常类型？ | `8 storage: bad page id` |
| [errors/entry_catch.cpp](errors/entry_catch.cpp) | `s06_entry_catch` | 为什么只在入口处接异常？ | `begin, insert 7, commit`、`begin, rollback (negative row)` 两行 |
| [errors/mini_status.cpp](errors/mini_status.cpp) | `s06_mini_status` | 不用异常时怎样报告错误？ | `1 0 no table cats` |
| [errors/status_or.cpp](errors/status_or.cpp) | `s06_status_or` | 怎样同时返回结果或者错误？ | `1 32 0 empty dim` |
| [errors/assertion.cpp](errors/assertion.cpp) | `s06_assertion` | 断言和错误码各管哪一类错误？ | `4` |
| [values/macro.cpp](values/macro.cpp) | `s06_macro` | 为什么两个名字能拼成一个变量名？ | `9` |
| [errors/macro_fn.cpp](errors/macro_fn.cpp) | `s06_macro_fn` | 带参数的宏为什么要加那么多括号？ | `5 9` |
| [errors/stringify.cpp](errors/stringify.cpp) | `s06_stringify` | 一个井号做什么？ | `rows * 2 = 6`、`rows > 5 = 0` 两行 |
| [errors/macro_block.cpp](errors/macro_block.cpp) | `s06_macro_block` | 多行宏为什么包一层 `do { } while (false)`？ | `bad quiet` |
| [errors/return_if_error.cpp](errors/return_if_error.cpp) | `s06_return_if_error` | 「出错就提前返回」的宏展开后是什么？ | `insert7 1 negative row \| insert7 1 negative row` |
| [errors/assign_or_return.cpp](errors/assign_or_return.cpp) | `s06_assign_or_return` | 「成功就赋值，失败就返回」的宏展开后是什么？ | `dim8 1 bad dim \| dim8 1 bad dim` |

准备好以后，从[第 1 篇：模板](1-templates.md)开始。
