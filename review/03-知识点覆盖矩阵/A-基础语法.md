# A　基础语法与细小语法覆盖矩阵

结论：入门级语法（变量、分支、循环、函数、数组、位运算）讲得扎实，绝大多数达到完整覆盖；缺口集中在真实工程高频出现的「细小写法」，包括带初始化语句的 `if`、匿名命名空间、全局 `::` 前缀、带底层类型的枚举、`dynamic_cast` 与向下转型、属性标记、花括号列表返回值。本文件的状态计数见 `统计-语言与并发.md`，由脚本从下表数出。

读表说明：

- 「Hector 证据」「Infinity 证据」两列写的是两份清单里的稳定编号加一处源码位置；写「—」表示该工程的清单没有这一条。两列都写「—」的行是清单之外的前置知识或用户点名的基础项，证据说明写在「知识点」列的括号里。
- 「学习工程对应文件」里的路径相对学习项目根目录，`README` 指该章的 `README.md`。
- 状态定义按任务书的七档。示例代码里用到但讲义和注释都没解释的语法，一律判「仅有提及」。
- 已达到完整覆盖的行，后三列写「—」。

| 序号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A-01 | 程序入口 `main`、`return 0` 与退出码（前置知识，源码未直接讲解） | — | — | `02-syntax/README.md:7-13`、`02-syntax/values/hello.cpp` | 完整覆盖 | — | — | — |
| A-02 | `std::cout` 与连续的 `<<`、换行符 `'\n'`（前置知识） | — | — | `02-syntax/README.md:11`、`02-syntax/values/hello.cpp:6` | 完整覆盖 | — | — | — |
| A-03 | 标准输入 `std::cin` 与错误输出 `std::cerr`（前置知识；Hector 只在 `main` 用 `fprintf(stderr)`，见 H-STL-25） | — | — | `01-clion/README.md:96` 只解释了 `std::endl` | 完全缺失 | 全项目没有任何从键盘读入的例子，也没有出现 `std::cerr`。 | 新增 `02-syntax/values/read_input.cpp`：读两个整数并求和，再用 `std::cerr` 打一行提示；讲义说明三个标准流各自的用途。 | P2 |
| A-04 | 基本类型 `int`、`float`、`double`、`bool`、`char`（前置知识） | — | — | `02-syntax/values/variables.cpp`、`02-syntax/README.md:74-78` | 完整覆盖 | — | — | — |
| A-05 | 固定宽度整数与 `size_t`，以及项目自己的数值别名体系 | H-SYN-08 `src/common/types.cppm:12` | I-LANG-01 `src/common/infinity_type.cppm:8-35` | `02-syntax/values/row_id.cpp:5-6`、`03-memory/view/row_slice.cpp:8`、`06-generic/README.md:90` | 基本覆盖 | 只出现了 `uint32_t`、`uint8_t`、`uint64_t`、`size_t`；没有一张表列出 `int8_t` 到 `int64_t` 的宽度，也没提 Infinity 的 `i8`、`u64`、`SegmentID` 这类成套别名。 | 在 `02-syntax/README.md` 的「选什么类型」一节加一张八行的宽度表，并贴出 `infinity_type.cppm` 的五行别名让读者对照。 | P2 |
| A-06 | 用 `using` 给类型起别名 | H-SYN-08 `src/common/types.cppm:12` | I-LANG-01 `src/common/infinity_type.cppm:8` | `02-syntax/values/row_id.cpp:6`、`05-standard/README.md:41`、`05-standard/README.md:60` | 完整覆盖 | — | — | — |
| A-07 | 旧式别名 `typedef`（前置知识；第三方头文件与生成代码里常见，两工程自写代码不用） | — | — | 无 | 完全缺失 | 读者在第三方头文件里遇到 `typedef` 时认不出它与 `using` 等价。 | 在 A-06 对应讲义后加一句对照：`typedef unsigned int RowId;` 等价于 `using RowId = unsigned int;`。 | P3 |
| A-08 | 命名空间的定义与用 `::` 取其中的名字 | H-SYN-01 `src/storage/file_wal_impl.cpp:453` | I-MOD-07 `src/common/third_party.cppm:139` | `02-syntax/functions/overload.cpp:3-12`、`02-syntax/README.md:11`、`07-build/02-library/include/lesson/distance.h:3-6` | 基本覆盖 | 讲了定义与限定访问，没有练习「同名函数放进两个命名空间」来说明它解决什么问题。 | 在 `overload.cpp` 旁新增 `02-syntax/functions/two_spaces.cpp`，两个命名空间各放一个 `add`。 | P2 |
| A-09 | 以 `::` 开头从全局命名空间查找（`::open`、`::absl::Status`、`using ::fmt::format`） | H-SYN-01 `src/storage/file_wal_impl.cpp:229` | I-MOD-07 `src/common/third_party.cppm:139` | 无 | 完全缺失 | 讲义只讲了 `A::b`，没有讲最左边什么都不写的 `::name`。读 WAL 代码时第一行就会遇到。 | 新增 `02-syntax/functions/global_scope.cpp`：命名空间里定义一个与全局同名的函数，分别用 `name()` 与 `::name()` 调用并打印。 | P1 |
| A-10 | 嵌套命名空间简写 `namespace a::b {` | H-SYN-02 `src/server/hector_service.h:17` | — | 无 | 完全缺失 | 没有出现这种写法。 | 在 A-09 的示例里把命名空间写成 `namespace lesson::index {`，讲义一句话说明等价于两层嵌套。 | P2 |
| A-11 | 匿名命名空间（文件级私有） | H-SYN-03 `src/common/bitmap_impl.cpp:17` | 清单未列，快照 `src/metrics/system_info_impl.cpp:54` | 无 | 完全缺失 | Hector 每个实现文件都以 `namespace {` 开头，学习项目没有出现，也没解释「只在本文件可见」。 | 在第 7 章新增 `07-build/01-pair/helper.cpp`：两个源文件各有一个匿名命名空间里的同名辅助函数，链接不冲突；去掉匿名命名空间后观察重复定义错误。 | P1 |
| A-12 | 命名空间别名 `namespace fs = std::filesystem;` | H-SYN-08 `src/storage/file_wal_impl.cpp:42` | — | 无 | 完全缺失 | 没有出现。 | 与 D 文件的 `std::filesystem` 示例合并，在同一个小程序里演示。 | P2 |
| A-13 | using 声明与 `using namespace` 指令 | H-SYN-08 `bench/hector_eval.cpp:32` | — | 无 | 完全缺失 | 没有出现，也没说明为什么头文件里不该写 `using namespace`。 | 在 A-08 的讲义后加一小节，对比 `using lesson::add;` 与 `using namespace lesson;`，各配三行代码。 | P2 |
| A-14 | 变量初始化的三种写法：花括号、等号、空花括号（前置知识） | — | — | `02-syntax/values/initialize.cpp`、`02-syntax/README.md:49-60`、`02-syntax/README.md:76` | 完整覆盖 | — | — | — |
| A-15 | 作用域与同名遮蔽（前置知识） | — | — | `02-syntax/values/scope.cpp`、`02-syntax/README.md:62-66` | 完整覆盖 | — | — | — |
| A-16 | `const` 变量与 `constexpr` 变量的区别 | H-SYN-25 `src/server/main.cpp:47` | I-LANG-03 `src/common/default_values.cppm:49` | `02-syntax/values/row_id.cpp:10-12`、`02-syntax/README.md:88` | 基本覆盖 | 只讲了局部变量；没讲命名空间级常量与类内常量。 | 见 A-17。 | P2 |
| A-17 | `constexpr` 常量的三种位置：命名空间级 `inline constexpr`、类内 `static constexpr`、函数内 | H-SYN-25 `src/common/types.cppm:17`、`src/common/bitmap.cppm:74` | I-LANG-03 `src/common/default_values.cppm:49-51` | `03-memory/view/row_slice.cpp:9` 只有函数内一种 | 部分覆盖 | 命名空间级与类内两种位置完全没出现，而这是两个工程定义容量、掩码等常量的唯一方式。 | 新增 `04-classes/data/constants.cpp`：命名空间级 `inline constexpr`、类内 `static constexpr`、函数内三处各定义一个常量并打印。 | P1 |
| A-18 | 算术运算、整数除法与取余（前置知识） | — | — | `02-syntax/values/division.cpp`、`02-syntax/README.md:78` | 完整覆盖 | — | — | — |
| A-19 | 运算符优先级与圆括号分组（前置知识） | — | — | `02-syntax/values/precedence.cpp`、`02-syntax/README.md:104` | 基本覆盖 | 只演示了乘法先于加法；没有提位运算优先级低于比较这个真实陷阱（`rows & mask != 0`）。 | 在 `02-syntax/README.md:184` 的位图表格后补一句，并让读者去掉 `bitmap.cpp:9` 的括号观察结果。 | P2 |
| A-20 | 比较运算、逻辑运算与短路求值，以及 `=` 与 `==` 的区别（前置知识） | — | — | `02-syntax/README.md:68-72`、`02-syntax/flow/filter.cpp`、`02-syntax/flow/short_circuit.cpp` | 完整覆盖 | — | — | — |
| A-21 | 赋值与复合赋值 `+=`、按位复合赋值 | H-SYN-21 `src/common/bitmap_impl.cpp:47` | I-SIMD-07 `src/common/default_values.cppm:51` | `02-syntax/values/initialize.cpp:9`、`02-syntax/bits/bitmap.cpp:6-11` | 完整覆盖 | — | — | — |
| A-22 | 前置与后置自增，自增结果直接作下标（`argv[++i]`） | H-SYN-32 `bench/hector_eval.cpp:72` | — | `02-syntax/flow/counter.cpp`、`02-syntax/flow/scan.cpp:8`、`02-syntax/README.md:143-153` | 完整覆盖 | — | — | — |
| A-23 | 数值之间的隐式转换与 `static_cast` | H-SYN-20 `src/common/byte_stream_impl.cpp:27` | I-LANG-23 `src/main/query_context_impl.cpp:130` | `02-syntax/values/conversion.cpp`、`02-syntax/values/division.cpp:10`、`02-syntax/README.md:86` | 完整覆盖 | — | — | — |
| A-24 | `reinterpret_cast`：把字节指针当字符指针，或把缓冲区内存当对象读 | H-SYN-20 `src/storage/byte_io_impl.cpp:14` | I-LANG-23 `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:969` | `03-memory/view/bytes.cpp:8`、`03-memory/README.md:176` | 部分覆盖 | 只有一个例子和一句话。没有讲它与 `static_cast` 的区别，没有讲什么时候合法，也没有 Infinity 那种把 `char*` 缓冲区转成结构体指针的用法。 | 新增 `03-memory/view/cast_four.cpp`，四种转换各用一次；讲义配一张「想做什么、该用哪种、编译器会不会检查」的四行表。 | P1 |
| A-25 | `dynamic_cast` 运行时判断真实类型 | H-SYN-20 `src/core/snapshot_impl.cpp:108` | I-LANG-23 `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:523` | 无 | 完全缺失 | 全项目没有出现。Infinity 有 118 行。 | 新增 `04-classes/polymorphism/downcast.cpp`：基类指针指向两种派生对象，`dynamic_cast` 成功与返回空指针各打印一次。 | P1 |
| A-26 | 用 `static_cast` 把基类指针向下转成派生类指针 | — | I-LANG-23 `src/main/query_context_impl.cpp:130` | 无 | 完全缺失 | 没有讲「已知真实类型时用 `static_cast`，不确定时用 `dynamic_cast`」的分工。 | 放进 A-25 的同一个示例，加两行对照。 | P1 |
| A-27 | `const_cast` | — | I-ADV-29 `src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:325` | 无 | 完全缺失 | 没有出现。 | 放进 A-24 的 `cast_four.cpp`，只演示去掉 `const` 调用一个不修改数据的旧接口。 | P3 |
| A-28 | `static_cast<void>(表达式)` 表示有意丢弃返回值 | H-SYN-20 `src/storage/file_wal_impl.cpp:333` | — | 无 | 完全缺失 | 没有出现。 | 与 A-62 的 `[[nodiscard]]` 示例合并：先看到警告，再用 `static_cast<void>` 消除。 | P2 |
| A-29 | 无符号整数回绕，以及无符号数作循环条件的陷阱 | H-PRE-03 `src/core/column_store_impl.cpp:245` | — | `02-syntax/values/unsigned_count.cpp`、`02-syntax/README.md:90-94` | 完整覆盖 | — | — | — |
| A-30 | 补码与符号扩展（`int8_t` 先转 `uint8_t` 再变宽） | H-PRE-03 `src/index/hnsw/hnsw_impl.cpp:174` | — | 无 | 完全缺失 | 讲义没有出现「补码」一词，也没有演示负的 8 位数直接变宽会得到一串 1。 | 新增 `02-syntax/bits/sign_extend.cpp`：`int8_t{-1}` 分别直接转 `uint32_t` 和先转 `uint8_t` 再转，打印两个结果。 | P2 |
| A-31 | 二进制与十六进制记数、`0x` 前缀 | H-PRE-01 `src/storage/file_wal_impl.cpp:47` | I-PRE-10 `src/storage/persistence/persistence_manager_impl.cpp:178` | `02-syntax/README.md:173-187`、`09-storage/README.md:80-91`、`09-storage/binary/encode.cpp:7` | 基本覆盖 | 二进制讲得细；十六进制到第 9 章才第一次出现，只解释了 `0xff` 一个值，没有十六进制与二进制每四位对应的换算练习。 | 在 `02-syntax/README.md` 的「怎样读位图」一节加一张 0 到 15 的十六进制对照表，并把 `bitmap.cpp` 的结果用 `std::hex` 再打印一次。 | P2 |
| A-32 | 整数字面量后缀 `u`、`U`、`ULL` 与带类型的花括号 `uint64_t{1} << n` | H-SYN-11 `src/common/bitmap_impl.cpp:47` | I-LANG-13 `src/storage/json_index/json_flattener_impl.cpp:28` | `02-syntax/bits/bitmap.cpp:5`、`02-syntax/README.md:179`、`02-syntax/values/variables.cpp:5` | 部分覆盖 | 只讲了 `u` 与 `f`。没有讲 `1 << 40` 为什么出错、为什么必须写成 `uint64_t{1} << 40`，而这正是两个工程位图代码的标准写法。 | 新增 `02-syntax/bits/wide_shift.cpp`：对比 `1u << 40`（编译器警告）与 `std::uint64_t{1} << 40`，再打印 `0x9e37ULL` 的类型宽度。 | P1 |
| A-33 | 十六进制浮点字面量 `0x1p-53` 与数字分隔符 `2'000'000` | H-SYN-12 `src/index/hnsw/hnsw_impl.cpp:43` | — | 无 | 完全缺失 | 没有出现。 | 在 A-32 的示例末尾加两行并各配一句注释。 | P3 |
| A-34 | 位运算：移位、按位与、按位或、取反，用于置位、清位、测位与字段打包 | H-SYN-21 `src/common/bitmap_impl.cpp:47-54` | I-SIMD-07 `src/common/default_values.cppm:51-52` | `02-syntax/bits/bitmap.cpp`、`02-syntax/bits/pack.cpp`、`02-syntax/README.md:173-195`、`05-standard/algorithm/mask.cpp` | 完整覆盖 | — | — | — |
| A-35 | 按位异或，以及用 `word &= word - 1` 清掉最低位的 1 | H-SYN-21 `src/common/bitmap_impl.cpp:89` | I-LANG-13 `src/storage/json_index/json_flattener_impl.cpp:28` | `06-generic/README.md:194` 只出现「按位异或」四个字 | 仅有提及 | 没有任何异或示例；遍历位图里所有 1 的经典循环没有出现。 | 新增 `02-syntax/bits/each_bit.cpp`：用 `word &= word - 1` 循环打印 `0b1010` 里每个 1 的位置，再用异或翻转一位。 | P2 |
| A-36 | 向上取整到对齐边界 `(n + a - 1) & ~(a - 1)` | — | I-ADV-22 `src/storage/knn_index/knn_hnsw/data_store/rabitq_vec_store.cppm:33` | 无 | 完全缺失 | 没有出现。 | 新增 `02-syntax/bits/align_up.cpp`：把 13 向上取整到 8 的倍数，逐步打印每个中间值的二进制。 | P2 |
| A-37 | `if` 与 `else`（前置知识） | — | — | `02-syntax/flow/filter.cpp`、`02-syntax/README.md:106` | 完整覆盖 | — | — | — |
| A-38 | 带初始化语句的 `if`（`if (auto s = f(); !s.ok())`） | H-SYN-13 `src/common/byte_stream_impl.cpp:34` | I-LANG-05 `src/main/query_context_impl.cpp:619` | 无 | 完全缺失 | 全项目没有一处带分号的 `if`。这是两个工程检查错误的固定写法，Hector 的 `RETURN_IF_ERROR` 宏展开后也是它。 | 新增 `02-syntax/flow/if_init.cpp`：`if (int row = find(4); row >= 0)`，并让读者在 `if` 之后使用 `row` 观察编译错误。 | P1 |
| A-39 | 对枚举做 `switch` 与 `break` | H-SYN-16 `src/core/engine_impl.cpp:123` | I-LANG-04 `src/common/status.cppm:25` | `02-syntax/flow/metric.cpp`、`02-syntax/README.md:110` | 完整覆盖 | — | — | — |
| A-40 | `case` 带花括号块、多个 `case` 连写共用代码、`default` 分支、`[[fallthrough]]` | H-SYN-16 `src/core/engine_impl.cpp:139`、`src/core/schema_impl.cpp:148` | I-LANG-06 `src/network/http/http_search_impl.cpp:242` | `02-syntax/README.md:110` 只说漏写 `break` 会继续执行 | 部分覆盖 | 没有 `default`，没有在 `case` 里声明变量需要花括号的说明，没有「有意连写两个 `case`」的例子。 | 新增 `02-syntax/flow/switch_blocks.cpp`：三个枚举值，前两个连写共用一段，第三个用花括号声明局部变量，再加 `default`。 | P1 |
| A-41 | 三段式 `for` 循环（前置知识） | — | — | `02-syntax/flow/coordinates.cpp`、`02-syntax/README.md:112-123` | 完整覆盖 | — | — | — |
| A-42 | 范围 `for` 循环，按值与按引用取元素 | H-SYN-14 `src/common/concurrent_bitmap_impl.cpp:144` | — | `02-syntax/flow/nearest.cpp:7`、`05-standard/README.md:96-105`、`05-standard/README.md:135`、`03-memory/view/mutable_span.cpp:5` | 完整覆盖 | — | — | — |
| A-43 | `while` 与 `do while`（前置知识） | — | — | `02-syntax/flow/scan.cpp`、`02-syntax/flow/do_while.cpp`、`02-syntax/README.md:155` | 完整覆盖 | — | — | — |
| A-44 | `break`、`continue`、`return` 各自的作用范围（前置知识） | — | — | `02-syntax/README.md:145-153`、`02-syntax/README.md:169`、`02-syntax/functions/early_return.cpp` | 完整覆盖 | — | — | — |
| A-45 | 不常见的 `for` 写法：`for (;;)`、省略初始化段、在初始化段声明非计数变量 | H-SYN-15 `src/index/hnsw/hnsw_impl.cpp:213`、`src/distance/metric_neon_impl.cpp:26` | — | 无（`08-concurrency/tasks/drain.cpp:14` 用的是 `while (true)`） | 完全缺失 | 三种写法都没出现。NEON 距离函数的三段循环正是「省略初始化段」的写法。 | 新增 `02-syntax/flow/for_forms.cpp`：同一个下标先按 4 个一组走、再逐个走完剩余，第二个循环写成 `for (; i < n; ++i)`。 | P2 |
| A-46 | 嵌套循环（前置知识） | — | — | `02-syntax/flow/matrix.cpp`、`02-syntax/README.md:125` | 完整覆盖 | — | — | — |
| A-47 | 三目运算符 | H-SYN-22 `src/common/bitmap_impl.cpp:27` | — | `02-syntax/functions/defaults.cpp:6`、`02-syntax/README.md:171` | 完整覆盖 | — | — | — |
| A-48 | `enum class` 的定义与用 `类型::选项` 取值 | H-SYN-10 `src/common/types.cppm:19` | I-LANG-04 `src/common/status.cppm:25` | `02-syntax/flow/metric.cpp:4`、`02-syntax/README.md:110` | 完整覆盖 | — | — | — |
| A-49 | `enum class` 指定底层类型与显式取值，并与整数互转 | H-SYN-10 `src/core/wal_codec.cppm:17` | I-LANG-04 `src/common/status.cppm:25` | 无 | 完全缺失 | 没有 `enum class X : uint16_t { a = 1 }` 的写法，也没讲枚举值怎样写进二进制日志、怎样用 `static_cast` 转回。 | 新增 `02-syntax/flow/enum_wire.cpp`：定义带 `uint8_t` 底层类型的记录类型，转成整数打印，再从整数转回并 `switch`。 | P1 |
| A-50 | 函数的声明与定义、形参与实参、返回值（前置知识） | — | — | `02-syntax/functions/square.cpp`、`02-syntax/functions/early_return.cpp`、`02-syntax/README.md:157-169` | 完整覆盖 | — | — | — |
| A-51 | 函数重载 | H-SYN-28 `src/distance/distance.cppm:30-32` | — | `02-syntax/functions/overload.cpp`、`02-syntax/README.md:163` | 完整覆盖 | — | — | — |
| A-52 | 默认实参，包括 `= {}` 与 `= SIZE_MAX` 这类默认值 | H-SYN-18 `src/storage/storage.cppm:64` | I-LANG-07 `src/common/utility/exception.cppm:65-67` | `02-syntax/functions/defaults.cpp`、`02-syntax/README.md:171` | 基本覆盖 | 只有整数默认值。没有讲默认实参只能写在声明处一次，也没有 `const Options &options = {}` 这种结构体默认值。 | 在 `defaults.cpp` 后新增 `02-syntax/functions/default_struct.cpp`：一个带两个字段的选项结构体作默认实参。 | P2 |
| A-53 | 未命名参数与注释里的参数名（`/*context*/`、`/*upsert=*/false`） | H-SYN-19 `src/server/hector_service.cpp:91` | — | 无 | 完全缺失 | 没有出现。 | 在 A-52 的讲义后加四行代码片段和一句解释，不必单独建文件。 | P2 |
| A-54 | 递归（用户点名的基础项；Infinity 另有 `constexpr` 递归哈希） | — | I-ADV-24 `src/common/analyzer/analyzer_pool_impl.cpp:46` | `03-memory/lifetime/frames.cpp`、`03-memory/README.md:121-134` | 完整覆盖 | — | — | — |
| A-55 | C 风格数组、下标从 0 开始、越界访问的后果（前置知识） | — | — | `02-syntax/flow/coordinates.cpp`、`02-syntax/README.md:114-123`、`03-memory/address/array_extent.cpp` | 完整覆盖 | — | — | — |
| A-56 | 多维数组（用户点名的基础项；Infinity 有 `masks[256][8]` 查表） | — | I-ADV-25 `src/common/simd/simd_common_tools_impl.cpp:27` | `02-syntax/flow/matrix.cpp`、`02-syntax/README.md:125` | 完整覆盖 | — | — | — |
| A-57 | 字符、C 字符串与结尾的 `'\0'` | H-SYN-23 `src/storage/file_wal_impl.cpp:46` | — | `02-syntax/values/characters.cpp`、`02-syntax/values/text.cpp`、`02-syntax/README.md:96-100` | 完整覆盖 | — | — | — |
| A-58 | 含 `\0` 的字面量必须显式给长度，以及 `\x48` 十六进制转义 | H-SYN-23 `src/storage/file_wal_impl.cpp:46-47` | — | `03-memory/view/bytes.cpp:9`、`03-memory/README.md:176` | 部分覆盖 | 讲了「传长度才不会在零字节处停下」，但用的是 `std::byte` 数组；没有出现字符串字面量里的 `\0` 与 `\x` 转义，也没有 `string_view("HWAL\1\0", 6)` 这种写法。 | 新增 `03-memory/view/magic.cpp`：用 `std::string_view kMagic("AB\0C", 4)` 与不带长度的版本对比 `size()`。 | P2 |
| A-59 | 原始字符串字面量 `R"(...)"` | H-SYN-24 `tests/server/service_integration_test.cpp:339` | — | 无 | 完全缺失 | 没有出现。只在 Hector 的测试里用到。 | 在 A-58 的示例末尾加一行，打印含双引号的文字。 | P3 |
| A-60 | 用花括号列表作返回值（`return {a, b};`、`return {};`）与作实参 | H-SYN-29 `src/distance/metric_impl.cpp:85` | I-ERR-01 `src/common/status.cppm:224` | `05-standard/rows/sequence.cpp:9` 用了 `push_back({4, 5, 6})`；`12-mini-engine/README.md:74` 解释了花括号作实参 | 部分覆盖 | 作实参讲了一句，作返回值完全没讲：没有说明编译器会按函数的返回类型去构造对象。读者看到 `return {chunk + off, dim_};` 时不知道构造的是 `span`。 | 新增 `04-classes/data/brace_return.cpp`：三个函数分别返回结构体、`std::vector<int>`、`std::span<const int>`，函数体都只写 `return {...};`。 | P1 |
| A-61 | 指定初始化（C++20） | H-SYN-17 `src/storage/file_wal_impl.cpp:197` | — | `04-classes/data/hit.cpp:11`、`04-classes/README.md:49`、`04-classes/data/union_value.cpp:9` | 完整覆盖 | — | — | — |
| A-62 | 属性 `[[nodiscard]]`、`[[maybe_unused]]`、`[[likely]]`、`[[unlikely]]` | H-SYN-33 `bench/distance_kernel_bench.cpp:34` | I-LANG-06 `src/common/utility/exception.cppm:40` | `source-guide/Infinity.md:74` 用一句话解释了 `[[nodiscard]]` | 仅有提及 | 章节讲义里没有双方括号语法。`[[nodiscard]]` 在 Infinity 有 908 行，读者会把它误认成数组或 lambda。 | 新增 `02-syntax/functions/attributes.cpp`：一个 `[[nodiscard]]` 函数，调用时不接返回值观察警告；循环变量加 `[[maybe_unused]]`。讲义说明双方括号是给编译器的提示，不改变程序含义。 | P1 |
| A-63 | `main` 的参数 `argc` 与 `argv` | H-SYN-32 `src/server/main.cpp:104` | — | `01-clion/args.cpp`、`01-clion/debugging.md:60` | 基本覆盖 | 讲了个数与下标；`char* argv[]` 与 Hector 写的 `char **argv` 是同一回事这一点没有说，此时读者也还没学指针。 | 在 `03-memory/README.md:105` 讲数组形参退化的那一段后加一句，回指 `args.cpp`。 | P2 |
| A-64 | `extern "C"` 与 `extern` 变量声明 | H-SYN-27 `src/server/main.cpp:40` | I-LANG-25 `src/bin/infinity_main.cpp:19` | 无 | 完全缺失 | 没有出现。 | 在 `07-build/README.md` 第 1 节后加一小段：C++ 会给函数名加上参数信息，`extern "C"` 让名字保持 C 的样子；配一个声明 `extern int shared_count;` 的两文件小例子 `07-build/01-pair/extern_var.cpp`。 | P2 |
| A-65 | 函数内部定义的局部结构体 | H-SYN-26 `src/index/inverted_impl.cpp:82` | — | 无 | 完全缺失 | 没有出现。 | 新增 `04-classes/data/local_struct.cpp`：在函数体里定义带一个成员函数的 `struct Cursor` 并立即使用。 | P2 |
| A-66 | C 结构体的值初始化与 `struct` 关键字前缀（`struct stat info{};`） | H-SYN-30 `src/storage/file_wal_impl.cpp:293` | — | 无 | 完全缺失 | 没有出现。 | 与 C 文件的 POSIX 文件接口示例合并讲。 | P3 |
| A-67 | 点号与箭头访问成员 | H-SYN-04 `src/server/main.cpp:78` | — | `04-classes/data/member_pointer.cpp`、`04-classes/README.md:52-54` | 完整覆盖 | — | — | — |
| A-68 | 连续解引用与取地址的组合：`**engine`、`&*allow`、`-*dot` | H-SYN-04 `src/core/table_impl.cpp:566`、H-SYN-34 `src/index/flat_sparse_index_impl.cpp:61` | — | `03-memory/address/indirect.cpp`（指针的指针）、`06-generic/values/grades.cpp:10`（对 `optional` 写 `*grade`） | 部分覆盖 | 两个零件各讲过一次，但没有把它们拼起来：对「装着智能指针的包装对象」连写两个星号，以及先取值再取地址的 `&*x`。 | 新增 `06-generic/values/double_star.cpp`：`std::optional<std::unique_ptr<int>>` 上依次写 `*box`、`**box`、`&**box`、`-**box` 并打印类型说明。 | P2 |
| A-69 | 嵌套尖括号从里向外读 | H-SYN-07 `src/core/columns.cppm:45` | I-LANG-10 `src/main/infinity.cppm:269` | `06-generic/README.md:5`、`06-generic/README.md:17`、`source-guide/Hector.md:97`、`source-guide/Infinity.md:75` | 完整覆盖 | — | — | — |
| A-70 | 同一行里多个 `const` 分别修饰谁 | H-SYN-06 `src/distance/distance.cppm:15` | — | `03-memory/README.md:75-97`、`03-memory/address/locked.cpp`、`04-classes/README.md:115-119`、`source-guide/Infinity.md:74` | 完整覆盖 | — | — | — |
| A-71 | `sizeof` 运算符 | H-TPL-01 `src/common/byte_stream_impl.cpp:24` | — | `02-syntax/values/characters.cpp:8`、`03-memory/address/array_extent.cpp:7`、`03-memory/README.md:103-105` | 完整覆盖 | — | — | — |
| A-72 | `static` 的三种含义：局部静态变量、类的静态成员、文件级内部链接 | — | I-TPL-18 `src/common/singleton.cppm:19-28` | `03-memory/lifetime/stack.cpp:5`、`03-memory/README.md:119`、`04-classes/data/static_member.cpp`、`04-classes/README.md:107-113` | 基本覆盖 | 前两种讲了；文件级的 `static` 函数只在 `11-frameworks/quality/bench.cpp:4` 被用到而没有解释；局部静态变量「首次经过时初始化且线程安全」没有说。 | 在 `03-memory/README.md:119` 后补一句初始化时机，并在 A-11 的匿名命名空间示例里顺带对比文件级 `static`。 | P2 |
| A-73 | `inline` 函数与 `inline` 变量：允许定义出现在多个翻译单元 | H-SYN-25 `src/common/types.cppm:17` | I-MOD-11 `src/main/logger.cppm:54-79` | `04-classes/README.md:111`、`07-build/README.md:21` | 部分覆盖 | 第 4 章说「后面学头文件时还会遇到」，第 7 章只说「不要把非内联函数定义放进头文件」，始终没有一个把函数标成 `inline` 后链接通过的例子。 | 在 `07-build/01-pair/` 增加练习：把 `square` 的定义搬进头文件触发重复定义，再加 `inline` 修复。 | P1 |
| A-74 | 翻译单元、声明与定义分离、链接、单一定义规则 | H-PRE-29 `src/index/index.cppm:18` | I-PRE-01（全部接口与实现单元） | `07-build/README.md:11-55`、`07-build/01-pair/`、`12-mini-engine/README.md:162` | 基本覆盖 | 讲了声明、定义、链接失败；没有出现「翻译单元」与「单一定义规则」这两个术语，读者查资料时对不上名字。 | 在 `07-build/README.md:21` 把两个术语各用一句话点出来。 | P2 |
| A-75 | 表达式求值顺序没有规定（前置知识） | — | — | `02-syntax/README.md:161` | 基本覆盖 | 只有一句话，没有可观察的例子。 | 可在 `square.cpp` 里让两个被调函数各打印一行，说明顺序不受保证。 | P3 |
| A-76 | `goto`（Hector 清单第 16 节确认未使用；Infinity 只在移植来的词干提取代码里出现，属可选） | — | 清单未列，快照 `src/common/analyzer/stemmer/api.cpp:25` | 无 | 完全缺失 | 没有出现。 | 第一遍可以不讲；如要补，在 `02-syntax/README.md:169` 后加一句「`goto` 存在但两工程自写代码都不用」。 | P3 |
| A-77 | IEEE 754 浮点数：有效位数、NaN、无穷、负零 | H-PRE-04 `src/index/top_k.cppm:15-17` | I-PRE-11 `src/planner/optimizer/index_scan/filter_expression_push_down_helper_impl.cpp:514` | `02-syntax/README.md:78` 只说「精度都有限」 | 仅有提及 | 没有 NaN、无穷、负零，没有「NaN 与任何数比较都为假」这条直接影响排序的规则。 | 新增 `02-syntax/values/float_special.cpp`：打印 `0.1f + 0.2f == 0.3f`、`nan < 1`、`nan == nan`、`-0.0f == 0.0f`，讲义配一张符号位、指数、尾数的示意。 | P1 |
| A-78 | 浮点加法不满足结合律，改变求和顺序会改变结果 | H-PRE-05 `src/distance/metric_autovec_impl.cpp:10` | — | `10-search/01-distance/neon.cpp:18` 直接用 `==` 比较两种求和结果 | 完全缺失 | 讲义没有提这件事；`neon.cpp` 用相等比较恰好成立，容易让读者以为分组求和与逐项求和总是相等。 | 在 `10-search/README.md:39` 一节补一段，并新增 `10-search/01-distance/reorder.cpp`：同一组数按两种顺序相加，打印差值。 | P2 |
| A-79 | 字节序与小端存储 | H-PRE-02 `src/common/byte_stream_impl.cpp:24-32` | I-PRE-20（`src/network` 的 PG 协议帧） | `09-storage/binary/encode.cpp`、`09-storage/binary/decode.cpp`、`09-storage/README.md:74-109`、`source-guide/Hector.md:138` | 基本覆盖 | 只做了两个字节；没有四字节或八字节的循环写法 `value >> (8 * i)`，没有说明本机是小端。 | 新增 `09-storage/binary/little_endian32.cpp`：用循环把 `uint32_t` 拆成四个字节再拼回。 | P2 |
| A-80 | `std::endian` 编译期判断本机字节序 | — | I-LANG-18 `src/common/utility/uuid.cppm:23` | 无 | 完全缺失 | 没有出现。 | 在 A-79 的示例里加一行打印 `std::endian::native == std::endian::little`。 | P3 |

## 本文件状态计数

下面的数字由脚本从上表逐行数出，本文件共 80 行。

| 完整覆盖 | 基本覆盖 | 部分覆盖 | 仅有提及 | 完全缺失 | 存在错误 | 暂时无法验证 |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 33 | 11 | 8 | 3 | 25 | 0 | 0 |

需要补充的行按优先级分布：P0 有 0 行，P1 有 14 行，P2 有 25 行，P3 有 8 行。完整覆盖的 33 行不设优先级。
