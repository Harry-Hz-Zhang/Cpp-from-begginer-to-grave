# C++ 基础与现代 C++ 教学内容审核

审核日期是 2026 年 12 月 13 日。审核范围是第 2 到 6 章的语法、类、标准库、模板、宏与错误处理，以及示例粒度和知识断层。指针、内存、所有权、移动语义另见同目录的《05-内存与对象生命周期审核》。本报告只做评审，没有修改项目里任何已有文件。

## 一、结论

**第 2 到 6 章已有的内容写得准确、示例足够小、练习可操作，这部分质量明显高于一般教程。它的问题在于「教到的都对，但离读懂 Hector 和 Infinity 还差一截」：真实工程里高频出现的十几种写法没有教，第 6 章末尾有一处跨度过大的跳跃，少数示例一次塞进了六到八个新概念。**

依据有以下六条。

1. **没有发现技术错误。** 我把第 2 到 6 章 114 个示例全部用 Apple clang 21 加 `-Wall -Wextra -Wpedantic` 和两种运行时检查器编译运行，全部通过且没有警告。讲义里 40 条「改一处会看到什么」的预言我逐条实测，全部成立，连第 6 章引用的编译器报错原文 `member reference base type 'const int' is not a structure or union` 都与本机输出一字不差。因此本报告的 P0 清单为空。
2. **讲义的写法适合初学者。** 每个示例 7 到 25 行；几乎每个小节都有「把某处改成某值，输出会变成什么，试完改回来」的练习；[02-syntax/README.md](../02-syntax/README.md) 和 [05-standard/README.md](../05-standard/README.md) 里的逐步变量表是很好的教学手段。
3. **覆盖面有明显缺口。** 按任务书清单逐项核对，本报告的覆盖表共 163 行，其中 35 行完全缺失，10 行仅有提及。缺失项里既有可以不教的（`std::any`、`constinit`），也有真实工程里天天出现的（`dynamic_cast`、模板特化、自定义哈希、`[[nodiscard]]`、多行宏）。
4. **存在一处严重的跳跃。** [06-generic/README.md](../06-generic/README.md) 第 194 行宣布「现在能读 Infinity 的 `MetaTree::MyHash` 了」，但那 9 行真实代码用到的 7 种写法里有 5 种在课程里没有出现过。
5. **「先用后讲」的情况确实存在，但多数给了一句话的说明。** 真正缺少铺垫的是第 3 章的智能指针（详见内存专题报告）和第 5 章的 lambda（比第 6 章的函数对象早出现，两者的关系始终没有点明）。
6. **没有过度工程化的问题。** 示例里几乎没有与教学目标无关的参数检查、异常处理或设计模式。问题在相反的方向：示例过于「干净」，学生没有见过任何出错的现象。

优先级统计：P0 为 0 条，P1 为 11 条，P2 为 14 条，P3 为 8 条。

### 我通读了哪些文件

根目录的 README.md（66 行）、CMakeLists.txt、main.cpp；第 2 章 [README.md](../02-syntax/README.md)（197 行）与 27 个示例；第 3 章 README.md（186 行）与 25 个示例；第 4 章 [README.md](../04-classes/README.md)（210 行）与 25 个示例；第 5 章 [README.md](../05-standard/README.md)（199 行）与 17 个示例；第 6 章 [README.md](../06-generic/README.md)（254 行）与 20 个示例；这五章各自的 CMakeLists.txt 中的输出核对规则。第 7 到 12 章我读了全部 `.cpp`、`.h`、`.cppm` 源码，用来检查它们用到了哪些前面没教的语法，这几章的讲义只做了关键词检索。`source-guide` 读了 README.md 与 Infinity.md 的前 120 行。第 1 章和 `cmake-build-debug` 没有读。

### 我实际编译验证了哪些内容

全部验证在 `mktemp -d` 创建的临时目录中进行，项目目录里没有产生任何文件。

- 第 2 到 6 章 114 个 `.cpp`：`clang++ -std=c++20 -Wall -Wextra -Wpedantic -fsanitize=address,undefined`，编译零警告，运行输出与各章 CMakeLists.txt 的期望一致。
- 讲义中的 40 条修改练习。其中 7 条是「应当编译失败」的练习，报错文字与讲义描述相符。
- 一条讲义没有提到的事实：[06-generic/templates/member_type.cpp](../06-generic/templates/member_type.cpp) 第 8 行的 `typename` 删掉以后，本机编译器仍然接受，输出不变（见 P2-1）。
- 本报告第六节给出的 6 段示例代码，输出写在各段之后。
- 两个真实工程快照中的写法，全部用 `grep -n` 核对过路径和行号。

没有做的事：没有联网查 cppreference；没有构建第 7、11 章里需要第三方库的目标。

## 二、逐项覆盖状态表

状态分六档：完整覆盖、基本覆盖、部分覆盖、仅有提及、完全缺失、存在错误。本报告范围内没有「存在错误」的条目。下文用「H」代表 Hector 快照的 `src` 目录，用「I」代表 Infinity 快照的 `src` 目录，括号里的数字是 `grep` 统计到的大致出现次数，Infinity 的统计包含生成代码和单元测试。

### 2.1 基础语法

| 知识点 | 学习项目对应文件 | 覆盖状态 | 缺什么 | 优先级 |
| --- | --- | --- | --- | --- |
| 程序结构与 `main` | 02 README 第 5–13 行，`values/hello.cpp` | 完整覆盖 | 无。 | — |
| `#include` 与预处理 | 02 README 第 7 行，07 README 第 21 行 | 基本覆盖 | 没有说明尖括号与双引号两种写法的区别。 | P3 |
| 命名空间 | 02 README 第 11 行，`functions/overload.cpp` 第 3–12 行 | 基本覆盖 | 匿名命名空间没有教（H 的 `core/fusion_impl.cpp` 第 15 行）；`using namespace` 没有提。 | P2 |
| 标识符命名规范 | 04 README 第 78 行只提到成员末尾的下划线 | 仅有提及 | 没有说明两个工程的命名习惯（`kMaxRows`、`rows_`、大写开头的函数名）。 | P3 |
| 基本类型 | `values/variables.cpp` | 基本覆盖 | 没有把各类型的大小与范围并排列出。 | P3 |
| 有符号与无符号 | `values/unsigned_count.cpp`，02 README 第 90–94 行 | 基本覆盖 | 有符号数与无符号数混合比较的陷阱没有示例。 | P2 |
| 定长整数 | `values/row_id.cpp`、`bits/pack.cpp` | 完整覆盖 | 无。 | — |
| 隐式与显式转换 | `values/division.cpp`、`conversion.cpp`、`deduction.cpp` | 基本覆盖 | 无。 | — |
| 四种 cast | `values/conversion.cpp`（`static_cast`），`03-memory/view/bytes.cpp`（`reinterpret_cast`） | 部分覆盖 | `dynamic_cast` 与 `const_cast` 完全没有，四种转换没有放在一起比较。 | P1 |
| 初始化方式与窄化 | `values/initialize.cpp`，02 README 第 49–60 行、第 86 行，`05-standard/rows/initialize.cpp` | 完整覆盖 | 无。 | — |
| 声明与定义 | `functions/square.cpp` 第 3–4 行与第 16 行，07 README 第 18–21 行 | 完整覆盖 | 无。 | — |
| 变量与常量 | `values/row_id.cpp`，02 README 第 88 行 | 完整覆盖 | 无。 | — |
| 作用域 | `values/scope.cpp`，02 README 第 62–66 行 | 完整覆盖 | 无。 | — |
| 存储期 | `03-memory/lifetime/stack.cpp`（局部静态变量） | 部分覆盖 | 全局变量、静态存储期没有系统讲；`thread_local` 在 `08-concurrency/threads/local.cpp` 第 6 行直接出现。 | P2 |
| 运算符与优先级 | `values/precedence.cpp` | 部分覆盖 | 只讲了加与乘。`bits/bitmap.cpp` 第 9 行的 `(rows & mask) != 0` 为什么必须加括号没有解释。 | P2 |
| 位运算 | `bits/bitmap.cpp`、`bits/pack.cpp`、`05-standard/algorithm/mask.cpp` | 基本覆盖 | 按位异或没有教，而 06 README 第 194 行直接提到它。 | P2 |
| 条件 | `flow/filter.cpp`、`flow/metric.cpp`、`functions/defaults.cpp` | 完整覆盖 | 无。 | — |
| 带初始化的 `if` | 无 | 完全缺失 | H 的 `common/status.h` 第 13 行，I 的 `storage/invertedindex/memory_indexer_impl.cpp` 第 500 行。 | P2 |
| 循环 | `flow/coordinates.cpp`、`nearest.cpp`、`scan.cpp`、`do_while.cpp` | 完整覆盖 | 无。 | — |
| 数组 | `flow/coordinates.cpp`，第 3 章多处 | 完整覆盖 | 无。 | — |
| 多维数组 | `flow/matrix.cpp` | 完整覆盖 | 无。 | — |
| 字符与字符串 | `values/text.cpp`、`values/characters.cpp` | 基本覆盖 | `const char*` 形式的字符串没有单独讲。 | P3 |
| 函数声明与定义 | `functions/square.cpp` | 完整覆盖 | 无。 | — |
| 重载 | `functions/overload.cpp` | 基本覆盖 | 只演示了参数个数不同，没有演示参数类型不同。 | P3 |
| 默认参数 | `functions/defaults.cpp` | 完整覆盖 | 无。 | — |
| 递归 | `03-memory/lifetime/frames.cpp` | 完整覆盖 | 无。 | — |
| 参数传递方式 | `03-memory/address/reference.cpp`、`array_parameter.cpp` | 基本覆盖 | 缺一张「按值、只读引用、可写引用、指针、右值引用各在什么时候用」的汇总表。 | P2 |
| 返回值 | `functions/square.cpp`、`early_return.cpp`、`04-classes/data/this_ref.cpp` | 基本覆盖 | 无。 | — |
| 函数指针 | `03-memory/address/function_pointer.cpp` | 完整覆盖 | 无。 | — |
| `auto` | `values/deduction.cpp`、`03-memory/address/auto_ref.cpp` | 完整覆盖 | 无。 | — |
| `decltype` | `06-generic/templates/decay.cpp` | 基本覆盖 | 无。 | — |
| `using` 别名 | `values/row_id.cpp` 第 6 行，`function_pointer.cpp` 第 7 行 | 完整覆盖 | 无。 | — |
| `typedef` | 无 | 完全缺失 | I 中有，多在生成代码与测试里。一句话说明它是 `using` 的旧写法即可。 | P3 |
| `enum class` | `flow/metric.cpp` | 基本覆盖 | 指定底层类型的写法没有教（H 的 `core/wal_codec.cppm` 第 17 行）。 | P2 |
| 不带 `class` 的 `enum` | 无 | 完全缺失 | 可选。 | P3 |
| `struct` 与 `class` | 04 README 第 74–76 行 | 完整覆盖 | 无。 | — |
| `static`（局部变量、类成员） | `03-memory/lifetime/stack.cpp`、`04-classes/data/static_member.cpp` | 完整覆盖 | 无。 | — |
| `static`（文件作用域的函数） | 无 | 完全缺失 | `11-frameworks/quality/bench.cpp` 第 4 行直接使用。 | P2 |
| `extern` | 无 | 完全缺失 | H 的 `server/main.cpp` 第 40 行有一处 `extern "C"`。 | P3 |
| `inline` | 04 README 第 111 行，07 README 第 21 行各一句 | 仅有提及 | I 中约 2000 处；H 的 `common/types.cppm` 第 17 行是 `inline constexpr`。 | P2 |
| `const` | 第 3 章，`04-classes/data/const_method.cpp` | 完整覆盖 | 无。 | — |
| `constexpr` 变量 | `values/row_id.cpp` 第 10 行，02 README 第 88 行 | 完整覆盖 | 无。 | — |
| `constexpr` 函数 | 无 | 完全缺失 | 见模板一节的「编译期计算」。 | P2 |
| `consteval` | 无 | 完全缺失 | I 中仅 2 处。 | P3 |
| `constinit` | 无 | 完全缺失 | 两个工程都没有用。 | P3 |
| `noexcept` | 无 | 完全缺失 | I 中约 1700 处。详见内存专题报告 P1-7。 | P1 |

### 2.2 细小语法的初学者解释

| 知识点 | 学习项目对应文件 | 覆盖状态 | 缺什么 | 优先级 |
| --- | --- | --- | --- | --- |
| `::` 的含义 | 02 README 第 11 行、第 110 行，04 README 第 101 行、第 113 行，06 README 第 84 行 | 基本覆盖 | 五处分散讲解，没有汇总。开头的 `::`（H 的 `status.h` 第 13 行 `::absl::Status`）没有讲。 | P1 |
| `.` 与 `->` | 04 README 第 5 行、第 52–54 行，`data/member_pointer.cpp` | 完整覆盖 | 无。 | — |
| `*` 在声明与表达式中 | `03-memory/address/pointer.cpp` 第 5 行与第 8 行，03 README 第 73–82 行 | 完整覆盖 | 无。 | — |
| `&` 在不同位置 | 03 README 第 73–82 行 | 基本覆盖 | 表里没有把按位与的 `&` 放进来对照。 | P1 |
| `&&` 是逻辑与还是右值引用 | `02-syntax/flow/filter.cpp`；04 README 第 158 行、第 176 行；06 README 第 114 行、第 130 行 | 部分覆盖 | 四种含义（逻辑与、右值引用、转发引用、成员函数限定）分散在三章，没有一处并排比较。 | P1 |
| 函数末尾的 `const` | `04-classes/data/constructor.cpp` 第 8 行，04 README 第 117 行 | 完整覆盖 | 无。 | — |
| 函数名前为什么加类名 | 04 README 第 101 行，`data/method.cpp` 第 12–15 行 | 完整覆盖 | 无。 | — |
| 头文件声明、另一个文件实现 | 07 README 第 18–21 行，`07-build/01-pair` | 基本覆盖 | 只演示了普通函数。类的拆分要到第 12 章的 `table.h` 才第一次出现，没有小示例。 | P1 |
| 嵌套尖括号 | 06 README 第 5 行、第 17 行 | 完整覆盖 | 无。 | — |
| 同一声明里多个 `const` | 03 README 第 84–97 行，04 README 第 117 行 | 完整覆盖 | 无。 | — |

### 2.3 类

| 知识点 | 学习项目对应文件 | 覆盖状态 | 缺什么 | 优先级 |
| --- | --- | --- | --- | --- |
| 成员变量与成员函数 | `data/hit.cpp`、`data/method.cpp` | 完整覆盖 | 无。 | — |
| 访问权限 | `data/constructor.cpp`，04 README 第 186–190 行 | 完整覆盖 | 无。 | — |
| `this` | `data/method.cpp`、`data/this_ref.cpp` | 完整覆盖 | 无。 | — |
| 构造函数 | `data/constructor.cpp` | 完整覆盖 | 无。 | — |
| 析构函数 | `lifetime/destructor.cpp` | 基本覆盖 | 只打印文字，没有释放真实资源。 | 见内存报告 |
| 成员初始化列表 | `data/constructor.cpp` 第 5–6 行，04 README 第 78 行 | 基本覆盖 | 没有说明为什么不在函数体里赋值，也没有说明引用成员和只读成员只能这样初始化（`09-storage/buffer/pin.cpp` 第 6 行用到）。 | P2 |
| 默认构造 | `data/default_constructor.cpp` | 完整覆盖 | 无。 | — |
| 委托构造 | `data/delegate.cpp` | 完整覆盖 | 无。 | — |
| 拷贝构造与拷贝赋值 | `lifetime/copy.cpp`、`lifetime/special.cpp` | 基本覆盖 | 示例类不持有资源。 | 见内存报告 |
| 移动构造与移动赋值 | `lifetime/move.cpp`、`lifetime/special.cpp` | 部分覆盖 | 没有手写实现。 | 见内存报告 |
| `explicit` | `data/constructor.cpp`，04 README 第 80 行 | 完整覆盖 | 无。 | — |
| `= default` | `data/default_constructor.cpp`、`data/comparison.cpp` | 完整覆盖 | 无。 | — |
| `= delete` | `lifetime/no_copy.cpp` | 完整覆盖 | 无。 | — |
| `friend` | `data/friend_access.cpp` | 完整覆盖 | 无。 | — |
| `static` 成员 | `data/static_member.cpp` | 完整覆盖 | 无。 | — |
| `const` 成员函数 | `data/const_method.cpp` | 完整覆盖 | 无。 | — |
| `mutable` | `data/mutable_member.cpp` | 完整覆盖 | 无。 | — |
| 运算符重载 | `data/comparison.cpp`（默认的 `==`），`06-generic/templates/functor.cpp`（`operator()`） | 部分覆盖 | 没有手写的 `operator<`、`operator[]`、`operator<<`，没有讲成员形式与非成员形式。 | P1 |
| 组合 | `polymorphism/composition.cpp` | 完整覆盖 | 无。 | — |
| 继承 | `polymorphism/protected_access.cpp`、`interface.cpp` | 基本覆盖 | 派生类怎样把参数交给基类构造函数没有教（I 的 `parser/expr/constant_expr.cpp` 第 37 行）。 | P1 |
| 多态、虚函数、纯虚函数、抽象类 | `polymorphism/interface.cpp`，04 README 第 194–198 行 | 完整覆盖 | 无。 | — |
| 虚析构 | `polymorphism/virtual_destructor.cpp` | 完整覆盖 | 无。 | — |
| `override` 与 `final` | `polymorphism/interface.cpp`，04 README 第 196 行 | 完整覆盖 | 无。 | — |
| 对象切片 | 无 | 完全缺失 | 按值传递派生类对象是初学者最常见的多态错误。 | P1 |
| 虚函数表原理 | 无 | 完全缺失 | 至少应让学生看到含虚函数的对象多出一个指针的大小。 | P2 |
| 工厂模式 | `polymorphism/factory.cpp` | 基本覆盖 | 工厂只能造一种对象，没有体现「选择」。 | P2 |
| 接口与实现分离 | `12-mini-engine/include/mini/table.h` 与 `src/table.cpp` | 部分覆盖 | 没有小示例；pimpl（把私有成员藏进实现文件的写法）没有教。 | P1（pimpl 为 P3） |
| 零法则、三法则、五法则 | 04 README 第 144 行、第 173 行 | 仅有提及 | 只出现了「五法则」这个名字。 | 见内存报告 P0-2 |
| 嵌套类型 | 无；`12-mini-engine/include/mini/table.h` 第 26 行直接使用 | 完全缺失 | I 的 `MetaTree::MyHash` 也是嵌套类型。 | P2 |

### 2.4 标准库

| 知识点 | 学习项目对应文件 | 覆盖状态 | 缺什么 | 优先级 |
| --- | --- | --- | --- | --- |
| `vector` | `rows/initialize.cpp`、`capacity.cpp`、`sequence.cpp` 等 | 完整覆盖 | 无。 | — |
| `array` | `rows/sequence.cpp`，05 README 第 15 行 | 基本覆盖 | 无。 | — |
| `deque` | 无 | 完全缺失 | I 约 30 处。可选扩展。 | P3 |
| `list` | 无 | 完全缺失 | I 的 `common/blocking_queue.cppm` 第 96 行。可选扩展。 | P3 |
| `map` | `lookup/binding.cpp`，05 README 第 18 行 | 基本覆盖 | 插入、删除、按键查找的示例都在 `unordered_map` 上，`map` 只演示了遍历。 | P3 |
| `unordered_map` | `lookup/dictionary.cpp` | 基本覆盖 | `contains`、`insert`、`erase`、遍历都没有。 | P2 |
| `set` | `lookup/deduplicate.cpp` | 基本覆盖 | 无。 | — |
| `unordered_set` | 无 | 完全缺失 | I 的 `storage/catalog/meta/meta_tree.cppm` 第 181–186 行连用六次。 | P2 |
| `queue` | `traversal/fifo.cpp` | 完整覆盖 | 无。 | — |
| `stack` | 无 | 完全缺失 | 可选扩展。 | P3 |
| `priority_queue` | `algorithm/heap.cpp` | 基本覆盖 | 小顶堆的三参数写法没有教，而 `10-search/03-graph/frontier.cpp` 第 11 行直接使用。 | P2 |
| `pair` | `rows/append.cpp` | 完整覆盖 | 无。 | — |
| `tuple` | `06-generic/templates/tuple.cpp` | 基本覆盖 | 无。 | — |
| `string` | `02-syntax/values/text.cpp` | 部分覆盖 | 只有追加、长度、下标。`substr`、`find`、比较、与 `string_view` 互转都没有。 | P2 |
| 迭代器 | `traversal/iterator.cpp`，05 README 第 77–105 行 | 完整覆盖 | 通过迭代器访问成员的 `it->first` 没有教，`10-search/06-fusion/rrf.cpp` 第 21 行用到。 | P2 |
| 迭代器失效 | 05 README 第 56 行、第 111 行，`traversal/erase.cpp` | 基本覆盖 | 扩容导致的失效没有示例。 | 见内存报告 P1-9 |
| 扩容 | 05 README 第 56 行 | 仅有提及 | 同上。 | 见内存报告 |
| `size` 与 `capacity` | `rows/capacity.cpp`，05 README 第 54 行 | 基本覆盖 | 示例本身不打印 `capacity()`，要学生自己加。 | P3 |
| `reserve` 与 `resize` | `rows/capacity.cpp` | 完整覆盖 | 无。 | — |
| `push_back` 与 `emplace_back` | `rows/append.cpp`，05 README 第 62–65 行 | 基本覆盖 | 两种写法在屏幕上看不出任何差别。 | P2 |
| 自定义比较器 | `algorithm/order.cpp` | 基本覆盖 | 只用于 `sort`。 | P2 |
| 自定义哈希 | 06 README 第 149 行指向 Infinity 的源码 | 仅有提及 | 课程里没有一个用结构体做哈希表键的示例。 | P1 |
| `sort` | `algorithm/order.cpp`、`distinct.cpp` | 完整覆盖 | 无。 | — |
| `partial_sort` | 无 | 完全缺失 | H 的 `core/fusion_impl.cpp` 第 44 行、`index/hnsw/int8.cppm` 第 57 行。 | P2 |
| `nth_element` | 无 | 完全缺失 | I 的 `storage/knn_index/knn_ivf/ivf_index_storage.cpp` 第 332 行。 | P3 |
| `find` | `lookup/dictionary.cpp`（成员函数形式） | 部分覆盖 | 算法形式的 `std::find` 在 `10-search/06-fusion/recall.cpp` 直接使用。 | P3 |
| `lower_bound` | `algorithm/lower.cpp` | 完整覆盖 | 无。 | — |
| `unique` 加 `erase` | `algorithm/distinct.cpp` | 完整覆盖 | 无。 | — |
| `transform` | 无 | 完全缺失 | H 没有用，I 约 16 处。 | P3 |
| Lambda 与捕获列表 | `algorithm/predicate.cpp`，`06-generic/templates/immediate.cpp` | 基本覆盖 | `[this]`、`[=]`、初始化捕获没有教。 | P1 |
| 函数对象 | `06-generic/templates/functor.cpp` | 基本覆盖 | 没有点明 lambda 就是编译器替你写的函数对象。 | P1（并入上一行） |
| `std::function` | `06-generic/templates/callback.cpp` | 基本覆盖 | 无。 | — |
| `optional` | `06-generic/values/grades.cpp`、`missing.cpp` | 完整覆盖 | 无。 | — |
| `variant` | `06-generic/values/cell.cpp`、`alternatives.cpp` | 完整覆盖 | 无。 | — |
| `visit` | `06-generic/values/cell.cpp` | 基本覆盖 | 无。 | — |
| `any` | 无 | 完全缺失 | 两个工程都没有用，不必补。 | P3 |
| `expected` | 无 | 完全缺失 | 两个工程都没有用，它们用 `StatusOr` 和自己的 `Status`。不必补。 | P3 |
| `ranges` 与 `views` | 无 | 完全缺失 | I 约 49 处，多为测试里的 `std::ranges::sort`。可选扩展。 | P3 |
| `chrono` | `11-frameworks/timing/clock.cpp` | 基本覆盖 | 无。 | — |
| `filesystem` | 无 | 完全缺失 | H 的 `core/engine_impl.cpp` 第 67–76 行；I 约 360 处。 | P2 |

### 2.5 模板与现代特性

| 知识点 | 学习项目对应文件 | 覆盖状态 | 缺什么 | 优先级 |
| --- | --- | --- | --- | --- |
| 函数模板 | `templates/square_of.cpp` | 完整覆盖 | 无。 | — |
| 类模板 | `templates/column.cpp` | 完整覆盖 | 无。 | — |
| 模板参数 | 06 README 第 44–46 行、第 64 行 | 完整覆盖 | 无。 | — |
| 非类型模板参数 | `templates/fixed.cpp` | 完整覆盖 | 无。 | — |
| 实例化 | 06 README 第 48 行 | 基本覆盖 | 「模板定义为什么要让使用者看得到」只在 07 README 第 21 行有一句。 | P2 |
| 特化 | 无 | 完全缺失 | I 中 `template <>` 约 740 处，例如 `planner/column_binding.cppm` 第 39 行。 | P1 |
| 偏特化 | 无 | 完全缺失 | I 的 `function/aggregate/first_impl.cpp` 第 59 行。 | P2 |
| 可变参数模板与参数包 | `templates/pack.cpp` | 基本覆盖 | 把参数包原样传给另一个函数的写法 `f(args...)` 没有教。 | P1 |
| 折叠表达式 | `templates/pack.cpp`，06 README 第 184 行 | 完整覆盖 | 无。 | — |
| `typename` 与依赖名 | `templates/member_type.cpp` | 基本覆盖 | 示例无法让学生观察到 `typename` 的必要性，见 P2-1。 | P2 |
| `type_traits` | `templates/dispatch.cpp`、`decay.cpp`，`04-classes/lifetime/no_copy.cpp` | 基本覆盖 | 无。 | — |
| `enable_if` | 无 | 完全缺失 | I 中自己写的代码只有一两处。可选。 | P3 |
| SFINAE | 无 | 完全缺失 | 同上，有了概念以后不必先学它。 | P3 |
| `if constexpr` | `templates/dispatch.cpp` | 完整覆盖 | 无。 | — |
| 概念（使用现成的） | `templates/constraint.cpp` | 基本覆盖 | 无。 | — |
| 概念（自己定义） | 无 | 完全缺失 | I 的 `parser/type/serialize.h` 第 26 行。 | P2 |
| `requires` 子句与表达式 | 无 | 完全缺失 | I 的 `storage/knn_index/knn_hnsw/hnsw_common.cppm` 第 37 行、第 135 行。 | P2 |
| 静态多态（CRTP） | 无 | 完全缺失 | I 的 `function/cast/cast_table.cppm` 第 24 行 `class CastTable : public Singleton<CastTable>`。 | P2 |
| 编译期计算 | 仅 `constexpr` 变量 | 仅有提及 | 没有 `constexpr` 函数，没有 `static_assert`（I 约 100 处）。 | P2 |
| 结构化绑定 | `05-standard/lookup/binding.cpp` | 完整覆盖 | 无。 | — |
| 尾置返回类型 | `templates/immediate.cpp` 第 7 行（仅 lambda） | 部分覆盖 | 普通函数的 `auto f() -> T` 没有。 | P3 |
| 泛型 lambda | `values/cell.cpp` 第 7 行，06 README 第 206 行一句 | 仅有提及 | 没有说明 `const auto&` 形参让 lambda 变成模板。 | P1（并入 MyHash 问题） |
| 类模板参数推导 | 无 | 完全缺失 | `08-concurrency/locks/mutex.cpp` 第 10 行的 `std::lock_guard lock(mutex);` 与 `tasks/merge.cpp` 第 12 行的 `std::array{9, 4, 7}` 直接使用。 | P2 |
| 属性标记 | 源码导读 Infinity.md 第 74 行一句 | 仅有提及 | I 中 `[[nodiscard]]` 约 900 处。 | P2 |
| 三路比较 | 无 | 完全缺失 | I 的 `planner/column_binding.cppm` 第 29 行。 | P2 |

### 2.6 预处理、宏与错误处理

| 知识点 | 学习项目对应文件 | 覆盖状态 | 缺什么 | 优先级 |
| --- | --- | --- | --- | --- |
| `#define` | `06-generic/values/macro.cpp`，`07-build/04-options` | 基本覆盖 | 无。 | — |
| 条件编译 | `07-build/04-options/main.cpp` 第 6–8 行 | 基本覆盖 | `#ifdef` 没有；I 的 `row_id.h` 用 `#ifdef __BIG_ENDIAN__` 切换字段顺序，04 README 第 72 行只说「作了专门处理」。 | P2 |
| 头文件保护 | 07 README 第 21 行讲了 `#pragma once` | 部分覆盖 | `#ifndef` 加 `#define` 的传统写法没有教（H 的 `common/status.h` 第 1–2 行）。 | P2 |
| 函数式宏 | `values/macro.cpp` | 部分覆盖 | 只有拼接名字这一种用途。 | P1 |
| 多行宏 | 无 | 完全缺失 | H 的 `common/status.h` 第 11–16 行、第 25–30 行。 | P1 |
| `#` 字符串化 | 无 | 完全缺失 | 可选。 | P3 |
| `##` 拼接 | `values/macro.cpp`，06 README 第 246 行 | 完整覆盖 | 无。 | — |
| `assert` 与 `static_assert` | 无 | 完全缺失 | I 中 `assert` 约 300 处。 | P2 |
| `try`、`catch`、`throw` | `values/unwind.cpp` | 基本覆盖 | `catch (...)` 没有（H 的 `server/main.cpp` 第 114 行）。 | P3 |
| 栈展开 | `values/unwind.cpp`，06 README 第 222–228 行 | 完整覆盖 | 无。 | — |
| 错误码 | `02-syntax/functions/early_return.cpp` 的 `-1` | 仅有提及 | 无。 | — |
| `Status` 与 `StatusOr` | `11-frameworks/rpc/status.cpp`，06 README 第 239 行 | 部分覆盖 | 唯一的示例依赖第三方库 Abseil，默认构建不包含。 | P1 |
| 提前返回宏 | 06 README 第 254 行一段文字 | 仅有提及 | 没有展开后的代码对照。 | P1 |

六张表共 163 行：完整覆盖 62 行，基本覆盖 43 行，部分覆盖 13 行，仅有提及 10 行，完全缺失 35 行，存在错误 0 行。

## 三、知识断层与「先用后讲」

### 3.1 前置依赖与真实的顺序问题

我按「后一个概念必须先懂前一个」整理了依赖链，再对照讲义的出现顺序。真实存在的倒置如下。

| 被提前使用的内容 | 出现位置 | 它依赖的前置知识在哪里才讲 | 提前出现时有没有说明 |
| --- | --- | --- | --- |
| 智能指针、`std::move`、「移动构造函数」 | 03 README 第 152–164 行，`owner/unique.cpp` 第 6–7 行 | 构造与析构在 04 README 第 78 行和第 144 行，模板在第 6 章 | 只有一句「尖括号中的 `int` 说明本例管理的是整数」。没有「后面在哪里细讲」。 |
| `std::vector` | `03-memory/view/span.cpp` 第 6 行 | 05 README 第 22 行 | 03 README 第 138 行有一句「下面的 `std::vector` 就能替你管理这段内存」。 |
| `std::string` 与成员函数调用 | `02-syntax/values/text.cpp` 第 5–8 行 | 类在第 4 章 | 02 README 第 98 行解释了点号的含义，这一处处理得当。 |
| 模板的静态成员 `std::numeric_limits<RowId>::digits` | `02-syntax/values/row_id.cpp` 第 10 行 | 模板在第 6 章，静态成员在 04 README 第 107 行 | 02 README 第 80 行教了「分两段读」，可以接受，但没有指向后文。 |
| 类型特征 `std::is_copy_constructible_v<Engine>` | `04-classes/lifetime/no_copy.cpp` 第 13–15 行 | 第 6 章 | 04 README 第 162 行有两句说明。这个工具与本节主题无关，见 4.3。 |
| 运算符重载 `operator==` | `04-classes/data/comparison.cpp` 第 8 行 | 课程没有专门讲运算符重载 | 04 README 第 131 行说明了 `a == b` 会调用它。 |
| Lambda | `05-standard/algorithm/predicate.cpp` 第 8 行 | 函数对象在 06 README 第 143 行 | 没有说明。两者的关系始终没有被点明。 |
| 泛型 lambda | `06-generic/values/cell.cpp` 第 7 行 | 课程没有讲 | 06 README 第 206 行只说「编译器会分别处理整数和字符串两种情况」。 |

任务书举的三个例子里，「没讲指针就讲智能指针」不成立（指针在前），「没讲函数对象就大量用 Lambda」成立，「没讲模板就出现复杂模板声明」基本不成立（第 6 章之前出现的尖括号都很浅，并且都有一句解释）。

### 3.2 第 6 章末尾的跳跃（P1-1）

- **文件与章节**：[06-generic/README.md](../06-generic/README.md)「一组数据存在一个对象里」一节，第 194 行。
- **原文**：「现在能读 Infinity 的 `src/storage/catalog/meta/meta_tree.cppm` 中的 `MetaTree::MyHash` 了。先找到外层 `std::apply`，确认被拆开的是哪个元组。再看匿名函数中的 `auto&&... elems`，它一次接住拆开的多个元素。内部的 `std::forward<decltype(elems)>(elems)...` 对每一个元素分别做转发。」
- **问题表现**：这段话对应的真实代码在 Infinity 快照的 `meta_tree.cppm` 第 132 至 141 行，共 9 行。它同时用到了下表的 7 种写法。

| 真实代码里的写法 | 课程里有没有对应的小示例 |
| --- | --- |
| `std::apply(函数, 元组)` | 有，`templates/tuple.cpp`。 |
| 一元右折叠 `(... ^ 表达式)` | 只有二元左折叠 `(0 + ... + values)`，形式不同。 |
| 按位异或 `^` 与左移组合 | 异或没有教过。 |
| `[](auto &&...elems)`，带参数包的泛型 lambda | 没有。 |
| `std::forward<decltype(elems)>(elems)...`，对参数包逐个转发 | 没有。`forward.cpp` 只转发单个参数。 |
| `std::hash<std::decay_t<T>>{}(t)`，先造一个临时函数对象再调用它 | 没有。 |
| `template <typename T, typename... Ts>`，一个普通参数加一个参数包 | 没有。 |

- **为什么是问题**：讲义用一句「现在能读了」把 5 个没教过的写法一次带过。初学者打开源码会发现自己一行也拆不开，并且会怀疑是自己没学好。
- **初学者在哪一步困惑**：第一眼就会卡在 `{}(t)` 上，他没有见过「类型后面跟空花括号再跟圆括号」。
- **应补充什么**：在这段话之前插入三个小示例，每个只加一种新写法。
- **建议的小 Demo**：`templates/pack_call.cpp`（把参数包传给另一个函数：`print(args...)`）；`templates/generic_lambda.cpp`（`[](const auto& x)` 分别用整数和字符串调用）；`templates/hash_call.cpp`（`std::hash<int>{}(7)` 拆成两步写再合成一步）。之后再给出 `MyHash` 的逐行对照表。
- **放在哪一章**：第 6 章 `tuple.cpp` 之后。
- **优先级**：P1。
- **修订后如何验证**：让学生遮住讲义，自己把 `GetHash(1, 2, 3)` 手工展开成不含省略号的表达式。

## 四、教学质量

### 4.1 原理是否讲清

下面五类问题各举两到三处带原文的例子。它们都不是错误，而是「说对了但没有说透」。

**只讲怎么写，没有讲为什么。**

| 位置 | 原文 | 缺的那个「为什么」 |
| --- | --- | --- |
| 04 README 第 78 行 | 「冒号后面的 `limit_(limit)` 在函数体开始前用这个参数初始化成员。」 | 为什么不在函数体里写 `limit_ = limit;`。答案是成员在进入函数体之前已经构造完毕，函数体里只能赋值，引用成员和只读成员根本不能赋值。 |
| 04 README 第 80 行 | 「`explicit` 要求调用者明确表达构造意图。」 | 不写会出什么事。一个接收 `Query` 的函数会悄悄接受整数 3，这个现象值得用三行代码演示。 |
| 05 README 第 64–65 行 | 「调用者先造出一个临时的 Field，再交给容器。」「容器在末尾构造新的一项。」 | 两种写法的代价差在哪里。示例输出完全相同，学生看不到差别。 |

**只给结论。**

| 位置 | 原文 | 缺的推导或现象 |
| --- | --- | --- |
| 05 README 第 157 行 | 「它不该排在自己前面，所以这里用 `<`，不能用 `<=`。」 | 用了 `<=` 会怎样。实际后果是排序算法可能读到数组之外，这属于未定义行为。 |
| 04 README 第 202 行 | 「缺少虚析构函数时，照样用这个基类指针删除派生对象会产生未定义行为。」 | 通常的表现是派生类的析构函数不执行。讲义选择了回避演示，这是稳妥的做法，但至少应说明常见后果。 |
| 03 README 第 138 行 | 「日常写一组数时，下面的 `std::vector` 就能替你管理这段内存。」 | 它怎样管理，学生此时还不知道析构函数。 |

**只讲语法，没有讲运行时发生了什么。**

| 位置 | 原文 | 运行时的事实 |
| --- | --- | --- |
| 04 README 第 198 行 | 「同一句调用根据实际对象执行不同实现，这就是这里的多态。」 | 程序怎样在运行时找到正确的函数。对象开头藏着一个指向函数表的指针，这是 `sizeof` 就能观察到的。 |
| 05 README 第 149 行 | 「这是一段可以直接写在当前位置的小函数，叫 lambda。」 | 编译器为它生成了一个类，`[limit]` 捕获的 5 就是这个类的成员变量。说清这一点，值捕获与引用捕获的区别就不需要背。 |
| 06 README 第 155 行 | 「`std::function` 可以保存符合这个要求的函数或函数对象。」 | 它与模板参数接收回调相比多了一次间接调用，这是 Hector 在热点路径用函数指针 `DistanceFn`（`distance/distance.cppm` 第 15 行）而在冷路径用 `std::function` 的原因。 |

**只有正确写法，没有错误写法的现象。**

| 位置 | 原文 | 缺的现象 |
| --- | --- | --- |
| 02 README 第 94 行 | 「如果 `row` 是无符号整数，`row >= 0` 永远为真。」 | 没有可运行的示例。可以用一个加了循环次数上限的倒序循环安全地演示。 |
| 04 README 第 162–171 行 | 用 `std::is_copy_constructible_v` 打印 `1 0 0`，再让学生手动加两行看报错。 | 报错才是这一节应当直接展示的现象，类型特征在这里反而绕了路。 |
| 04 README 第 80 行 | 「如果写成 `Query a = 3;`，编译器会拒绝这种隐式转换。」 | 没有展示去掉 `explicit` 之后「错误的代码居然能编译」这一面。 |

**术语没有先解释。**

| 位置 | 原文 | 问题 |
| --- | --- | --- |
| 03 README 第 156 行 | 「实际转交动作由接收方的移动构造函数完成。」 | 「构造函数」要到第 4 章才定义。 |
| 06 README 第 130 行 | 「保留原始实参的值类别。」 | 「值类别」这个词在全部讲义里没有定义过，前文只分别说过「左值」和「右值」。 |
| 03 README 第 136 行与 05 README 第 185 行 | 「通常会在堆上为它分配空间。」「它用一种叫堆的数据结构维护当前最优先的元素。」 | 同一个「堆」字指两件完全无关的事，讲义没有提醒。 |

### 4.2 示例粒度

我逐个记录了 114 个示例引入的新概念数。总体情况很好：行数在 7 到 25 行之间，按我的记录，绝大多数示例只引入一到三个新概念。下面是同时承担过多任务的示例。

| 文件 | 行数 | 同时引入的新概念 | 建议怎样拆 |
| --- | ---: | --- | --- |
| [04-classes/polymorphism/interface.cpp](../04-classes/polymorphism/interface.cpp) | 25 | 公开继承、虚函数、纯虚函数、抽象类、虚析构、`override`、`final`、基类引用调用，共 8 个。 | 拆成三步：先只有一个虚函数和一次覆盖；再把基类函数改成纯虚并尝试创建基类对象看报错；最后再加 `final`。 |
| [04-classes/data/constructor.cpp](../04-classes/data/constructor.cpp) | 19 | `class`、`public` 与 `private`、构造函数、初始化列表、`explicit`、只读成员函数、只读对象，共 7 个。 | 拆成 `access.cpp`（只讲公开与私有）、`constructor.cpp`（构造与初始化列表）、`explicit.cpp`（去掉关键字看隐式转换）。 |
| [02-syntax/values/row_id.cpp](../02-syntax/values/row_id.cpp) | 15 | `using` 别名、定长整数、`numeric_limits` 的尖括号与双冒号、`constexpr`、`const auto`、后缀 `u`，共 6 个。 | 拆成 `alias.cpp`（别名与定长整数）和 `constant.cpp`（`const` 与 `constexpr` 的对比）。 |
| [03-memory/owner/unique.cpp](../03-memory/owner/unique.cpp) | 9 | `make_unique`、尖括号里的类型、`std::move`、移动构造、与 `nullptr` 比较、作用域结束时释放，共 6 个。 | 先用一个示例只创建和使用独占指针，再用第二个示例转移所有权。 |
| [03-memory/address/readonly.cpp](../03-memory/address/readonly.cpp) | 17 | 只读引用、指向只读数据的指针、只读指针、`nullptr`，共 4 个，且前三个极易混淆。 | 把 `nullptr` 单独拿出来做一个示例。 |
| [03-memory/view/bytes.cpp](../03-memory/view/bytes.cpp) | 11 | `std::byte`、`reinterpret_cast`、带长度的字符串构造、字符串中间的零字节，共 4 个。 | 先用一个示例只做「用字符指针逐字节打印一个整数」。 |
| [04-classes/data/static_member.cpp](../04-classes/data/static_member.cpp) | 18 | 静态数据成员、`inline static`、静态成员函数、在构造函数里使用计数器，共 4 个。 | 可以保留，但 `inline` 需要单独的说明。 |
| [06-generic/templates/dispatch.cpp](../06-generic/templates/dispatch.cpp) | 16 | 返回类型推导、`if constexpr`、类型特征、两个分支返回不同类型，共 4 个。 | 先用一个两个分支返回相同类型的版本。 |
| [06-generic/templates/consume.cpp](../06-generic/templates/consume.cpp) | 17 | 成员函数的 `&&` 限定、两次含义不同的 `std::move`，共 3 个，但都很难。 | 增加一个不带限定的对照版本，让学生看到在左值上调用为什么危险。 |

示例规范方面还有四点。

1. **文件开头的目标注释缺失（P2）。** 根目录 [README.md](../README.md) 第 9 行写着「文件开头的注释解释这次要观察什么」，但 114 个示例中有 97 个在第一行代码之前没有任何注释，`05-standard/algorithm/order.cpp` 和 `06-generic/templates/fixed.cpp` 两个文件一条注释都没有。
2. **预期输出不在文件里（P2）。** 预期输出只写在各章 README 的表格和 CMakeLists.txt 的正则表达式里。学生单独打开一个 `.cpp` 时，看不到它应该打印什么。建议每个文件第一行统一写成「目标：……。预期输出：……」。
3. **至少有 16 个示例没有修改练习（P2）。** 例如 `03-memory/address/indirect.cpp`、`void_pointer.cpp`、`lifetime/stack.cpp`、`owner/weak.cpp`，`04-classes/data/hit.cpp`、`union_value.cpp`，`05-standard/rows/view.cpp`、`traversal/fifo.cpp`、`algorithm/heap.cpp`，`06-generic/templates/fixed.cpp`、`column.cpp`、`tuple.cpp`、`values/missing.cpp`、`cell.cpp`、`alternatives.cpp`、`macro.cpp`。其余示例的练习都写明了改什么、会看到什么、怎样恢复，这一点做得好。
4. **少数文件名不达意（P3）。** `lifetime/special.cpp`、`lifetime/handle.cpp`、`templates/consume.cpp`、`templates/decay.cpp`、`algorithm/lower.cpp` 单看名字猜不出内容。另外 `05-standard/algorithm/mask.cpp` 与 `02-syntax/bits/bitmap.cpp` 内容几乎相同。

### 4.3 过度工程化与防御性编程

结论是基本没有这类问题。全部示例里只有 `09-storage/files/file.cpp` 与 `recovery/log_file.cpp` 检查了 `tmpfile` 的返回值，这是必要的检查。唯一值得一提的是 `04-classes/lifetime/no_copy.cpp` 为了让程序能运行并打印结果，引入了三个与主题无关的类型特征。

同时我也确认了没有被容忍的真实缺陷：第 2 到 6 章的示例在两种检查器下没有任何报告。第 8 章不在本次范围内，我只通读了源码，没有发现明显的数据竞争，`atomic/publish.cpp` 的写入与读取顺序是正确的。

### 4.4 技术论断核对

我逐条核对了五章讲义与注释里的技术论断，没有发现错误。下面三处属于「表述可以更严谨」，都不影响学生理解，定为 P3。

| 位置 | 原文 | 说明 |
| --- | --- | --- |
| `02-syntax/values/deduction.cpp` 第 5 行 | 「没有 f 后缀的小数字面量通常是 double。」 | 没有后缀时一定是 `double`，「通常」二字可以删去。 |
| 04 README 第 158 行 | 「名字后面有两个 `&` 的参数可以匹配允许被移动的对象。」 | 两个 `&` 跟在类型名后面，「名字」容易被理解成参数名。 |
| 06 README 第 84 行 | 「前面的 `typename` 明确告诉编译器，双冒号右边的这个名字代表类型。」 | 说法正确，但这个位置按 C++20 的规则可以省略，见 P2-1。 |

讲义引用两个真实工程的地方我也全部核对了，文件与内容都对得上，包括 Hector 的 `common/types.cppm` 第 12 行、`common/bitmap_impl.cpp` 第 43–47 行、`index/top_k.cppm` 第 38 行、`core/filter_impl.cpp` 第 76 行、`common/status.h` 第 21–34 行，以及 Infinity 的 `common/blocking_queue.cppm` 第 43 行与第 57 行、`storage/buffer/buffer_obj.cppm` 第 89–90 行与第 125 行、`storage/buffer/buffer_handle_impl.cpp` 第 26–60 行。

## 五、具体问题清单

P1-1 已在 3.2 节完整写出。下面是其余的 P1 问题，随后是 P2 与 P3 的简表。

### P1-2　四种类型转换只教了两种

- **文件与章节**：[02-syntax/README.md](../02-syntax/README.md) 第 86 行；[03-memory/README.md](../03-memory/README.md) 第 176 行。
- **原文**：「`static_cast<int>(3.75)` 去掉小数部分得到 3」；「`reinterpret_cast<const char*>` 在这里提供按字符查看原始字节的方式」。
- **问题表现**：`dynamic_cast` 和 `const_cast` 在全部讲义里没有出现，四种转换各自能做什么、不能做什么也没有放在一起。
- **为什么是问题**：`dynamic_cast` 是「拿着基类指针，想知道它实际是哪个派生类」的标准做法，学完多态自然会遇到。
- **初学者在哪一步困惑**：读到下面的 Hector 代码时，不知道这一行可能得到空指针。
- **真实工程证据**：Hector 的 `core/snapshot_impl.cpp` 第 108 行 `const auto *graph = dynamic_cast<const HnswIndex *>(slot.dense_index.get());`。Infinity 的 `planner/logical_planner_impl.cpp` 第 152 行在同一行里连用 `const_cast` 和 `static_cast`。统计上 I 有约 4100 处 `static_cast`、720 处 `reinterpret_cast`、130 处 `dynamic_cast`、40 处 `const_cast`。
- **应补充什么**：一个四段式的小示例和一张对照表，代码见第六节示例 2。
- **建议的小 Demo**：`polymorphism/casts.cpp`。
- **放在哪一章**：第 4 章多态之后。
- **优先级**：P1。
- **修订后如何验证**：学生能预测对一个 `FlatIndex` 对象做两次 `dynamic_cast` 分别得到非空和空。

### P1-3　`&&`、`&`、`*`、`::` 的多种含义没有汇总

- **文件与章节**：分散在 02 README 第 106 行，03 README 第 73–82 行，04 README 第 158 行与第 176 行，06 README 第 114 行与第 130–139 行。
- **问题表现**：每一处单独看都讲得清楚，但 `&&` 的四种含义分在三章里，学生需要自己拼起来。03 README 第 73 行有一句很好的话：「一个符号出现在变量声明里和出现在计算式里，可能有完全不同的意思。」这句话值得扩展成一页速查表。
- **为什么是问题**：任务书把这几个符号列为必须有适合初学者解释的细小语法。真实代码里它们经常同时出现在一行。
- **初学者在哪一步困惑**：读 Infinity 的 `bool Enqueue(T &&task)`（`common/blocking_queue.cppm` 第 57 行）时，他不确定这是转发引用还是普通右值引用。06 README 第 139 行专门回答了这个问题，但需要先找得到。
- **应补充什么**：第六节示例 1 的速查表。
- **放在哪一章**：第 6 章末尾，或者单独一页并从各章链接过去。
- **优先级**：P1。
- **修订后如何验证**：给学生 10 行摘自两个工程的声明，让他标出每个符号属于表中的哪一行。

### P1-4　对象切片没有讲

- **文件与章节**：[04-classes/README.md](../04-classes/README.md) 第 198 行；[polymorphism/interface.cpp](../04-classes/polymorphism/interface.cpp) 第 17 行。
- **原文**：「这个例子使用基类引用，工厂例子则使用指向基类的智能指针。」
- **问题表现**：讲义说了用引用或指针，没有说按值传会怎样。
- **为什么是问题**：把 `const Score& method` 写成 `Score method` 只差一个符号。对抽象类编译器会报错，但对普通基类不会，派生类的部分会被悄悄丢掉。
- **初学者在哪一步困惑**：他会问「为什么多态一定要用指针或引用？」
- **应补充什么**：第六节示例 3，实测输出 `base scan`。
- **建议的小 Demo**：`polymorphism/slicing.cpp`。
- **放在哪一章**：第 4 章 `interface.cpp` 之后。
- **优先级**：P1。
- **修订后如何验证**：学生能在运行前预测两个函数分别打印什么。

### P1-5　派生类怎样构造基类没有讲，手写运算符重载缺失

- **文件与章节**：第 4 章继承与比较两部分；[data/comparison.cpp](../04-classes/data/comparison.cpp) 第 8 行。
- **问题表现**：继承示例里的基类全都没有带参数的构造函数。运算符重载只有编译器生成的 `==` 一种。
- **为什么是问题**：真实的类层次里，派生类构造函数的初始化列表第一项通常就是基类。真实的值类型通常手写一整组比较运算符。
- **初学者在哪一步困惑**：读到下面的代码时，分不清冒号后面是在初始化成员还是在调用基类构造函数。
- **真实工程证据**：Infinity 的 `parser/expr/constant_expr.cpp` 第 37 行 `ConstantExpr::ConstantExpr(ConstantExpr &&constant_expr) noexcept : ParsedExpr(ParsedExprType::kConstant) {`。Infinity 的 `parser/type/complex/row_id.h` 第 49 至 58 行手写了六个比较运算符，而 04 README 第 72 行已经把学生带到了这个文件。
- **应补充什么**：`polymorphism/base_init.cpp`（基类构造函数接收一个名字并打印，派生类通过初始化列表传入，观察构造与析构顺序）；`data/less_than.cpp`（手写 `operator<` 后把对象放进 `std::set` 或交给 `std::sort`）。
- **放在哪一章**：第 4 章。
- **优先级**：P1。
- **修订后如何验证**：学生能预测 `base_init` 的输出顺序是「基类构造、派生类构造、派生类析构、基类析构」。

### P1-6　自定义哈希与以结构体为键的哈希表缺失

- **文件与章节**：[06-generic/README.md](../06-generic/README.md) 第 149 行。
- **原文**：「Infinity 在 `src/storage/catalog/meta/meta_tree.cppm` 里定义了函数对象 `MetaTree::MyHash`。它的 `operator()` 把一组值算成一个整数，供哈希表查找时使用。」
- **问题表现**：课程里所有哈希表的键都是 `std::string` 或 `int`。学生不知道换成自己的结构体需要补哪两样东西。
- **为什么是问题**：把自定义类型当键是数据库代码的日常。它恰好把函数对象、运算符重载、模板参数三样知识串在一起，是很好的综合练习。
- **真实工程证据**：Infinity 的 `meta_tree.cppm` 第 181 至 186 行连续六个 `std::unordered_set<std::tuple<...>, MyHash>`；`planner/column_binding.cppm` 第 39 至 43 行通过特化 `std::hash` 达到同样目的；`planner/optimizer/index_scan/filter_expression_push_down.cppm` 第 75 行与第 82 至 83 行成对定义了 `operator==` 和哈希函数对象。
- **应补充什么**：第六节示例 4。
- **建议的小 Demo**：`05-standard/lookup/hash_key.cpp`。
- **放在哪一章**：第 5 章查找一节，排在第 6 章的函数对象之后讲，或者把函数对象提前到第 5 章。
- **优先级**：P1。
- **修订后如何验证**：让学生删掉哈希表的第三个模板参数，读懂编译器报的错。

### P1-7　Lambda 与函数对象的关系没有点明，`[this]` 与初始化捕获缺失

- **文件与章节**：[05-standard/README.md](../05-standard/README.md) 第 145–151 行；[06-generic/README.md](../06-generic/README.md) 第 143–149 行。
- **问题表现**：第 5 章先教 lambda，第 6 章再教函数对象，两处互不引用。捕获方式只教了 `[limit]`、`[&limit]`、`[&]`。
- **为什么是问题**：`functor.cpp` 里的 `Within{3}` 与 `predicate.cpp` 里的 `[limit](int n) { ... }` 是同一件事的两种写法，点明以后，「值捕获复制一份、引用捕获要小心寿命」就成了显然的推论。
- **真实工程证据**：Hector 的 `core/snapshot_impl.cpp` 第 26 行与 `core/engine_impl.cpp` 第 108 至 109 行都用 `[this]` 把成员函数包成回调。Infinity 的 `storage/invertedindex/memory_indexer_impl.cpp` 第 499 行用了初始化捕获 `[offline, weak_ptr = weak_from_this()]`。
- **应补充什么**：把函数对象挪到 lambda 之前，或在 `predicate.cpp` 旁边放一个等价的手写函数对象版本并排对照。新增 `templates/capture_this.cpp`，演示在成员函数里用 `[this]` 访问成员。
- **放在哪一章**：第 5 章与第 6 章。
- **优先级**：P1。
- **修订后如何验证**：学生能把一个带值捕获的 lambda 改写成等价的结构体。

### P1-8　模板特化完全缺失

- **文件与章节**：第 6 章，无对应内容。
- **问题表现**：学生学会了通用模板，但没有见过「给某个具体类型单独写一个版本」。
- **为什么是问题**：`template <>` 这种空尖括号的写法如果没人解释，看起来像是写漏了。
- **真实工程证据**：Infinity 的 `planner/column_binding.cppm` 第 39 行，`planner/expression_binder_impl.cpp` 第 1418 行，`planner/optimizer/index_scan/index_filter_evaluators_impl.cpp` 第 300 行与第 306 行。
- **应补充什么**：第六节示例 5，实测输出 `4 3`。
- **建议的小 Demo**：`templates/specialize.cpp`。
- **放在哪一章**：第 6 章 `column.cpp` 之后。
- **优先级**：P1。
- **修订后如何验证**：学生删掉特化版本后重新运行，第二个数会变成 `std::string` 对象本身的字节数，他能解释为什么。

### P1-9　多行宏与提前返回宏没有展开对照，`Status` 没有自带示例

- **文件与章节**：[06-generic/README.md](../06-generic/README.md) 第 254 行；[06-generic/values/macro.cpp](../06-generic/values/macro.cpp)；[11-frameworks/rpc/status.cpp](../11-frameworks/rpc/status.cpp)。
- **原文**：「把它想象成三条展开后的语句。先把函数结果存进一个临时变量。如果结果包含错误，就从当前函数返回错误。成功时取出值赋给左边的变量。」
- **问题表现**：这段文字描述是准确的，但任务书要求「复杂宏有展开后的普通代码对照」，这里只有文字。课程里唯一的宏示例只演示了拼接名字。唯一的 `StatusOr` 示例依赖 Abseil，默认构建不包含它。
- **为什么是问题**：这两个宏是 Hector 源码里出现最多的语句形式之一，Hector 的 `src` 目录里 `Status` 一词出现了约 200 次。看不懂它们就看不懂任何一个会失败的函数。宏里的 `return` 会让调用它的函数返回，这一点违反初学者的直觉，必须用展开后的代码给他看。
- **初学者在哪一步困惑**：他看到 `HECTOR_RETURN_IF_ERROR(wal_->SaveSnapshot(...));` 这一行时，不知道函数可能在这一行就结束了。
- **真实工程证据**：Hector 的 `common/status.h` 第 11 至 16 行（多行宏、`do { } while (false)`、带初始化的 `if`）与第 25 至 30 行；使用处例如 `core/snapshot_impl.cpp` 第 26 行与 `core/engine_impl.cpp` 第 108 行。
- **应补充什么**：第六节示例 6。它不依赖任何第三方库，用一个 6 行的 `Status` 结构体把「宏版本」和「展开版本」写成两个函数并排运行，输出完全相同。
- **建议的小 Demo**：`values/return_if_error.cpp`，以及一个不依赖第三方库的 `values/status.cpp`。
- **放在哪一章**：第 6 章 `macro.cpp` 之后。
- **优先级**：P1。
- **修订后如何验证**：学生能把一行 `RETURN_IF_ERROR(check(row));` 手工展开，并指出哪个 `return` 结束的是外层函数。

### P1-10　类的声明与定义分到两个文件，没有小示例

- **文件与章节**：[07-build/README.md](../07-build/README.md) 第 18–21 行；`07-build/01-pair`；[04-classes/data/method.cpp](../04-classes/data/method.cpp)。
- **问题表现**：`method.cpp` 在同一个文件里演示了类外定义，`01-pair` 用普通函数演示了头文件与源文件。两者的结合要到第 12 章的 `table.h` 和 `table.cpp` 才第一次出现，那里同时还有命名空间、嵌套结构体、`std::vector` 成员。
- **为什么是问题**：两个真实工程的每个类都是这样组织的（Infinity 用模块接口文件 `.cppm` 加实现文件 `_impl.cpp`）。任务书把「为什么函数在头文件声明却在另一个文件实现」列为必须解释的问题。
- **真实工程证据**：Infinity 的 `storage/buffer/buffer_handle.cppm` 第 27 至 39 行只有声明，`buffer_handle_impl.cpp` 第 24 行起才是定义。
- **应补充什么**：`07-build/01b-class/`，包含 `counter.h`、`counter.cpp`、`main.cpp` 三个文件，把 `method.cpp` 的 `Index` 类原样拆开。讲义说明三件事：头文件告诉别人这个类有哪些成员；实现文件写函数体；改了实现文件只需重编它自己。
- **放在哪一章**：第 7 章 `01-pair` 之后。
- **优先级**：P1。
- **修订后如何验证**：学生把一个成员函数的定义从 `.cpp` 挪进头文件，再让两个源文件都包含它，读懂链接器的重复定义报错。

### P1-11　`noexcept` 完全缺失

详见内存专题报告的 P1-7。这里只补充一点：`noexcept` 不仅与移动有关，Infinity 的哈希函数对象也带它（`filter_expression_push_down.cppm` 第 83 行），学生读代码时会在各种函数末尾见到。

### P2 问题

| 编号 | 位置 | 问题 | 真实工程证据 | 建议 |
| --- | --- | --- | --- | --- |
| P2-1 | `06-generic/templates/member_type.cpp` 第 8 行，06 README 第 75–86 行 | 小节标题问「为什么有时 `typename` 写在函数体里」，但我实测删掉这个 `typename` 后本机编译器照常通过，输出不变。C++20 放宽了别名声明里的要求，学生无法通过实验看到它的必要性。 | I 的 `unit_test/.../test_dist_func2_ut.cpp` 第 45 行。 | 把示例改成块作用域里的普通变量声明 `typename Container::value_type first = rows.front();`。我实测这种写法删掉 `typename` 后报错 `missing 'typename' prior to dependent type name`。 |
| P2-2 | 第 7 到 12 章 | 后续章节使用了前面没教的语法，见下方专表。 | — | 逐项补一句说明或一个小示例。 |
| P2-3 | 根 README 第 9 行 | 讲义承诺文件开头有目标注释，97 个文件没有。 | — | 每个文件首行写明目标与预期输出。 |
| P2-4 | 各章 README | 至少 16 个示例没有修改练习。 | — | 按 4.2 节列出的文件逐个补。 |
| P2-5 | 03 README 第 136 行，05 README 第 185 行 | 「堆」一词两种含义没有区分。 | — | 在 05 README 第 185 行加一句说明。 |
| P2-6 | 第 6 章 | 自己定义概念、`requires` 缺失。 | I 的 `hnsw_common.cppm` 第 37 行、第 124 行、第 135 行。 | 新增 `templates/concept_define.cpp`。读 HNSW 之前必须补。 |
| P2-7 | 第 6 章 | CRTP 缺失。 | I 的 `function/cast/cast_table.cppm` 第 24 行。 | 新增 `templates/crtp.cpp`，用单例基类做例子。 |
| P2-8 | 第 4 章 | 三路比较缺失。 | I 的 `planner/column_binding.cppm` 第 29 行。 | 在 `comparison.cpp` 旁边加 `spaceship.cpp`。 |
| P2-9 | 第 2 章或第 4 章 | `[[nodiscard]]` 等属性缺失。 | I 的 `common/status.cppm` 第 446 行。 | 新增一个忽略返回值时出现警告的示例。 |
| P2-10 | 第 6 章 | `assert` 与 `static_assert` 缺失。 | I 的 `planner/expression_binder_impl.cpp` 第 1376 行。 | 新增 `values/assertion.cpp`。 |
| P2-11 | 第 5 章 | `unordered_set`、`partial_sort`、`filesystem`、`string` 常用操作缺失。 | 见 2.4 表。 | 各补一个小示例；`partial_sort` 可以直接接在 `order.cpp` 后面。 |
| P2-12 | 第 2 章 | 带初始化的 `if`、指定底层类型的枚举、匿名命名空间、文件作用域的 `static` 缺失。 | 见 2.1 表。 | 各补一句说明加三五行代码。 |
| P2-13 | 第 4 章 | 虚函数表没有任何可观察的示例。 | — | 新增 `polymorphism/vptr_size.cpp`，只比较两个 `sizeof`。 |
| P2-14 | `05-standard/rows/append.cpp` | `push_back` 与 `emplace_back` 的差别不可见。 | H 的 `core/table_impl.cpp` 第 536 行。 | 用会打印构造与移动的类型重做这个示例。 |

**第 7 到 12 章用到、但第 2 到 6 章没有教过的语法：**

| 写法 | 首次出现位置 | 前面是否教过 |
| --- | --- | --- |
| 类模板参数推导 `std::lock_guard lock(mutex);` | `08-concurrency/locks/mutex.cpp` 第 10 行 | 没有。 |
| 类模板参数推导 `std::array{9, 4, 7}` | `08-concurrency/tasks/merge.cpp` 第 12 行，`11-frameworks/query/lazy.cpp` 第 6 行 | 没有。 |
| `thread_local` | `08-concurrency/threads/local.cpp` 第 6 行 | 没有。 |
| 一行声明两个变量 `int first = 0, second = 0;` | `08-concurrency/locks/readers.cpp` 第 20 行，`09-storage/files/text.cpp` 第 14 行 | 03 README 第 65 行建议不要这样写，后面自己用了。 |
| 十六进制字面量 `0xff` | `09-storage/binary/encode.cpp` 第 7 行 | 没有。 |
| C 风格文件接口 `std::FILE*`、`fscanf(..., &number, &value)` | `09-storage/files/file.cpp` 第 6 行，`recovery/log_file.cpp` | 没有。 |
| 三参数的 `priority_queue` 与 `std::greater` | `10-search/03-graph/frontier.cpp` 第 11 行 | 没有。 |
| 通过迭代器访问成员 `best->first` | `10-search/06-fusion/rrf.cpp` 第 21 行 | 只教过 `*it`。 |
| `map` 的 `at()` | `10-search/05-sparse/inverted.cpp` 第 18 行 | 没有。 |
| `std::erase_if` | `11-frameworks/query/filter_text.cpp` 第 17 行 | 没有，第 5 章教的是手写循环加 `erase`。 |
| 文件作用域的 `static` 函数 | `11-frameworks/quality/bench.cpp` 第 4 行 | 没有。 |
| 不写名字的形参 `grpc::ServerContext*,` | `11-frameworks/rpc/service.h` 第 7 行 | 没有。 |
| 类里嵌套定义结构体 | `12-mini-engine/include/mini/table.h` 第 26 行 | 没有。 |
| `std::stable_sort` | `12-mini-engine/src/table.cpp` 第 24 行 | 没有，但注释解释了。 |

### P3 问题

| 编号 | 位置 | 问题 | 建议 |
| --- | --- | --- | --- |
| P3-1 | `02-syntax/values/deduction.cpp` 第 5 行 | 「通常是 double」中的「通常」不必要。 | 删去两个字。 |
| P3-2 | 04 README 第 158 行 | 「名字后面有两个 `&`」容易误解。 | 改成「类型后面」。 |
| P3-3 | 4.2 节列出的文件 | 文件名不达意，`mask.cpp` 与 `bitmap.cpp` 重复。 | 改名或合并。 |
| P3-4 | 第 2 章 | `typedef`、不带 `class` 的枚举、`extern` 缺失。 | 各用一句话说明即可。 |
| P3-5 | 第 5 章 | `deque`、`list`、`stack`、`nth_element`、`transform`、`ranges` 缺失。 | 作为选读，不必全加。 |
| P3-6 | 第 6 章 | `enable_if`、SFINAE、`consteval`、普通函数的尾置返回类型缺失。 | 读到对应源码时再补。 |
| P3-7 | 无 | `std::any`、`std::expected`、`constinit` 缺失。 | 两个工程都没有用，建议不加。 |
| P3-8 | 根目录 `main.cpp` 第 3–17 行 | 保留着 CLion 模板生成的带 HTML 标签的提示注释。 | 第 1 章如果不依赖它们，可以清理。 |

## 六、合格示例：改到什么程度才算过关

下面的代码都已在临时目录中用 `clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined` 编译运行。

### 示例 1：符号速查表（对应 P1-3）

这张表建议作为独立的一页，每一行链接到已有的小示例。

| 你看到的写法 | 它出现在哪里？ | 这里表示什么？ | 在哪个示例里练过？ |
| --- | --- | --- | --- |
| `a && b` | 两个表达式之间 | 逻辑与，左边为假就不算右边。 | `02-syntax/flow/short_circuit.cpp` |
| `Page&& other` | 函数形参的类型后面，类型是确定的 | 右值引用，只接受临时对象或 `std::move` 的结果。 | `04-classes/lifetime/special.cpp` |
| `T&& value`，且 `T` 是这个函数自己的模板参数 | 函数模板的形参 | 转发引用，左值右值都能接。 | `06-generic/templates/forward.cpp` |
| `take() &&` | 成员函数的参数括号后面 | 只允许在右值对象上调用这个成员函数。 | `06-generic/templates/consume.cpp` |
| `a & b` | 两个整数之间 | 按位与。 | `02-syntax/bits/bitmap.cpp` |
| `&row` | 一个变量前面 | 取地址。 | `03-memory/address/pointer.cpp` |
| `int& alias` | 声明里的类型后面 | 引用，给已有对象起另一个名字。 | `03-memory/address/reference.cpp` |
| `[&]` 或 `[&limit]` | lambda 的方括号里 | 按引用捕获外面的变量。 | `05-standard/algorithm/predicate.cpp` |
| `int* p` | 声明里的类型后面 | 指针。 | `03-memory/address/pointer.cpp` |
| `*p` | 一个指针或迭代器前面 | 取出它指向的对象。 | `03-memory/address/rebind.cpp`、`05-standard/traversal/iterator.cpp` |
| `a * b` | 两个数之间 | 乘法。 | `02-syntax/values/precedence.cpp` |
| `std::cout` | 名字空间名后面 | 到这个名字空间里找名字。 | `02-syntax/values/hello.cpp` |
| `Metric::InnerProduct` | 枚举类型名后面 | 这个枚举的一个选项。 | `02-syntax/flow/metric.cpp` |
| `void Index::add()` | 类名后面，出现在函数定义里 | 这个函数是该类的成员。 | `04-classes/data/method.cpp` |
| `Page::created()` | 类名后面，出现在调用里 | 调用静态成员函数，不需要对象。 | `04-classes/data/static_member.cpp` |
| `Container::value_type` | 模板参数后面 | 取这个类型内部定义的另一个类型。 | `06-generic/templates/member_type.cpp` |
| `::mmap(...)` | 最前面，左边什么都没有 | 明确到全局范围找这个名字，避免与同名成员混淆。 | 待补。 |

### 示例 2：四种类型转换（对应 P1-2）

建议文件名是 `04-classes/polymorphism/casts.cpp`。这个示例一次展示四种转换，本身偏大，适合作为学完多态后的复习；正式写入课程时，建议把 `dynamic_cast` 那一段单独做成一个示例。

```cpp
#include <cstdint>
#include <iostream>

struct Index { virtual ~Index() = default; };
struct FlatIndex : Index { int rows{3}; };
struct GraphIndex : Index {};

int main() {
    // static_cast：编译期就能确定怎样转换的相关类型，例如小数转整数。
    int whole = static_cast<int>(3.75);

    // dynamic_cast：运行时检查基类指针实际指向的是不是这个派生类，不是就得到空指针。
    FlatIndex flat;
    Index* base = &flat;
    bool is_flat = dynamic_cast<FlatIndex*>(base) != nullptr;
    bool is_graph = dynamic_cast<GraphIndex*>(base) != nullptr;

    // reinterpret_cast：不改变任何字节，只换一种类型去看同一段内存。
    std::uint32_t number = 0x41424344;
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&number);

    // const_cast：去掉只读限定。只有原对象本身不是 const 时，写入才是合法的。
    int row = 7;
    const int* reader = &row;
    *const_cast<int*>(reader) = 9;

    std::cout << whole << ' ' << is_flat << is_graph << ' ' << bytes[0] << ' ' << row << '\n';
}
```

本机实测输出是 `3 10 D 9`。其中的 `D` 取决于处理器的字节顺序，本机是低位字节在前，所以最先看到的是 `0x44`。测试的正则表达式不应写死这个字符，讲义正好借它引出字节顺序。

### 示例 3：对象切片（对应 P1-4）

建议文件名是 `04-classes/polymorphism/slicing.cpp`。

```cpp
#include <iostream>

struct Operation {
    virtual ~Operation() = default;
    virtual const char* name() const { return "base"; }
};

struct Scan : Operation {
    const char* name() const override { return "scan"; }
};

void by_value(Operation op) { std::cout << op.name() << ' '; }       // 复制时只留下基类部分。
void by_reference(const Operation& op) { std::cout << op.name() << '\n'; }

int main() {
    Scan scan;
    by_value(scan);
    by_reference(scan);
}
```

实测输出是 `base scan`。练习：把基类的 `name` 改成纯虚函数，`by_value` 会无法编译，学生由此理解「抽象类不能按值传递」是编译器在帮他挡住这个错误。

### 示例 4：用自己的结构体当哈希表的键（对应 P1-6）

建议文件名是 `05-standard/lookup/hash_key.cpp`。

```cpp
#include <cstddef>
#include <functional>
#include <iostream>
#include <unordered_map>

struct RowId {
    int segment;
    int offset;
    bool operator==(const RowId& other) const = default;   // 哈希表找到桶后，用它确认是不是同一个键。
};

// 函数对象：把一个 RowId 算成一个整数，哈希表用这个整数决定去哪个桶里找。
struct RowIdHash {
    std::size_t operator()(const RowId& id) const noexcept {
        return std::hash<int>{}(id.segment) ^ (std::hash<int>{}(id.offset) << 1);
    }
};

int main() {
    std::unordered_map<RowId, float, RowIdHash> distances;
    distances[RowId{2, 7}] = 1.5f;
    std::cout << distances.count(RowId{2, 7}) << ' ' << distances.count(RowId{2, 8}) << '\n';
}
```

实测输出是 `1 0`。讲义需要先把 `std::hash<int>{}(id.segment)` 拆成两句讲：`std::hash<int> hasher{};` 创建一个函数对象，`hasher(id.segment)` 调用它。写成一行只是省掉了变量名。讲完这个示例，Infinity 的 `MyHash` 就只剩下参数包一个新东西。

### 示例 5：模板特化（对应 P1-8）

建议文件名是 `06-generic/templates/specialize.cpp`。

```cpp
#include <iostream>
#include <string>

// 通用版本：大多数类型直接报告占几个字节。
template<class T>
struct Width {
    static int bytes(const T&) { return sizeof(T); }
};

// 全特化：尖括号留空，后面写明这是专门给 std::string 准备的版本。
template<>
struct Width<std::string> {
    static int bytes(const std::string& text) { return static_cast<int>(text.size()); }
};

int main() {
    std::cout << Width<int>::bytes(7) << ' ' << Width<std::string>::bytes("cat") << '\n';
}
```

实测输出是 `4 3`。

### 示例 6：提前返回宏与它展开后的样子（对应 P1-9）

建议文件名是 `06-generic/values/return_if_error.cpp`。它不依赖任何第三方库。

```cpp
#include <iostream>
#include <string>

struct Status {
    std::string message;                       // 空字符串表示成功。
    bool ok() const { return message.empty(); }
};

// 反斜杠表示宏定义延续到下一行。do { } while (false) 让整段展开结果像一条普通语句。
#define RETURN_IF_ERROR(expr)              \
    do {                                   \
        Status status_ = (expr);           \
        if (!status_.ok()) return status_; \
    } while (false)

Status check(int row) {
    if (row < 0) return Status{"negative row"};
    return Status{};
}

Status insert_with_macro(int row) {
    RETURN_IF_ERROR(check(row));
    std::cout << "insert" << row << ' ';
    return Status{};
}

// 下面是预处理器展开宏之后，编译器真正看到的函数体。
Status insert_expanded(int row) {
    do {
        Status status_ = (check(row));
        if (!status_.ok()) return status_;
    } while (false);
    std::cout << "insert" << row << ' ';
    return Status{};
}

int main() {
    std::cout << insert_with_macro(7).ok() << ' ' << insert_with_macro(-1).message << " | ";
    std::cout << insert_expanded(7).ok() << ' ' << insert_expanded(-1).message << '\n';
}
```

实测输出是 `insert7 1 negative row | insert7 1 negative row`。两半完全相同，说明两个函数是同一段代码。讲义要强调三点。第一，宏里的 `return` 结束的是 `insert_with_macro`，所以传入 -1 时 `insert` 没有被打印。第二，`do { } while (false)` 只执行一次，它的作用是让宏后面可以正常跟一个分号。第三，学生可以在 CLion 里把光标放在宏调用上查看展开结果。讲完这个示例再读 Hector 的 `status.h` 第 11 至 16 行，只多出「带初始化的 `if`」一个新写法。

## 七、建议的修订顺序

1. 先处理内存专题报告里的两条 P0，因为它们会改动第 3 章与第 4 章的顺序。
2. 再补本报告的 P1-9（宏与 `Status`）、P1-6（自定义哈希）、P1-1（`MyHash` 的铺垫）。这三条直接决定学生能否读懂两个工程里最常见的语句。
3. 然后补 P1-2、P1-4、P1-5、P1-8、P1-10。每条对应一到三个不超过 30 行的新文件。
4. P1-3 的速查表和 P2-3 的文件头注释可以放在最后统一做，它们不引入新知识，但能明显降低回头查找的成本。
5. P3 中标明「两个工程都没有用」的三项建议不要加，避免课程继续变宽。
