# N　查询处理与服务层：覆盖矩阵

结论：第 11 章用四个二十行的小程序让学生知道了「解析、逻辑计划、物理计划、算子」这几个词各指什么，并给出了 Infinity 查询入口的阅读路线；第 2 节的 gRPC 例子让学生跑通了一次进程内调用。但课程没有任何一处讲词法与语法分析是怎样工作的（Infinity 的解析器由 flex 和 bison 生成，语法文件有 4487 行），没有讲算子之间怎样传递一批数据、计划怎样被拆成片段交给线程，也没有讲服务进程怎样启动和优雅关闭。

本文件共 38 行。状态计数（脚本从下表数出）：完整覆盖 2，基本覆盖 7，部分覆盖 6，仅有提及 7，完全缺失 16，存在错误 0，暂时无法验证 0。优先级计数：P0 0，P1 7，P2 13，P3 16。

读表说明：各列含义与 `H-编译链接与工程组织.md` 相同。审核基线是修订前快照。Hector 没有 SQL 层，所以解析、计划、优化各行的 Hector 证据为「—」。Infinity 清单里这一领域夹有很多纯语言特性条目（例如位域、匿名联合体、三路比较、成员模板全特化），它们由另一份矩阵负责，下表只收与数据库设计有关的部分，并按家族合并。gRPC 与 Protobuf 的接口用法见 J 文件，这里只收服务层的设计。

## 一、解析

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| N01 | 用标准库把一小段查询文本拆成列名、符号和数字（`std::istringstream` 与 `>>`） | — | I-GEN-03（`expression_parser.y` 解析过滤条件字符串） | `11-frameworks/README.md:13`–`52`；`11-frameworks/query/parse.cpp`、`filter_text.cpp` | 完整覆盖 | 无 | 无 | — |
| N02 | 词法分析与语法分析的分工：前者把字符流切成记号，后者判断记号怎样组合；解析结果是一棵语法树 | — | I-PRE-22；I-PAR-04 到 I-PAR-11 `src/parser/lexer.l`；I-PAR-12 到 I-PAR-25 `src/parser/parser.y`；I-PAR-45、I-PAR-46 | `source-guide/Infinity.md:101` 两句；`11-frameworks/README.md:52` 说明四个小程序没有实现 SQL 语法 | 仅有提及 | 课程的例子一步就读出了三个值，没有「先切记号、再按规则组合」的两步，也没有「树」。学生打开 `parser.y` 时不知道那些规则在描述什么。 | 新增 `11-frameworks/query/tokens.cpp`：把 `c1 < 7 AND c2 > 3` 切成记号数组并打印；再新增 `tree.cpp`：用一个小结构体表示比较节点和 AND 节点，手工递归下降建出树并打印。两个文件各四十行以内。 | P1 |
| N03 | bison 语法文件怎样读：`%token`、`%type`、`%union`、规则与 `$$`、`$1`，运算符的结合性与优先级声明 | — | I-PAR-12 到 I-PAR-25 `src/parser/parser.y`；I-PRE-22 | 检索 `bison`、`%token` 在课程正文中为零（只有 `source-guide/Infinity.md:101` 出现文件名） | 完全缺失 | 这是读懂「Infinity 支持什么语法」的唯一途径。不要求会写，但要能从一条规则读出它接受什么输入、构造了哪个语法树节点。 | 在 `source-guide/Infinity.md` 第 5 节加一小节：贴出 `parser.y` 里一条最短的规则（例如 `LIMIT` 子句），逐个符号解释；再给一张表说明五个最常见的声明。不要求安装 bison。 | P1 |
| N04 | flex 词法文件怎样读：模式与动作、关键字大小写不敏感、起始条件处理字符串 | — | I-PAR-01、I-PAR-03 到 I-PAR-11 `src/parser/lexer.l` | `source-guide/Infinity.md:101` 一句（在 `lexer.l` 里找 `SELECT`） | 仅有提及 | 只需认得「左边是正则表达式，右边是匹配后执行的代码」。 | 并入 N03 的小节，加三行示例。 | P2 |
| N05 | 生成代码的工作方式：语法文件由脚本生成 `parser.cpp` 并提交进仓库，生成的文件不需要读；对外只有一个 `SQLParser::Parse` 接口 | — | I-GEN-01 到 I-GEN-05 `src/parser/generate_parser.sh:1`–`2`；`src/parser/sql_parser.cpp:29`–`42`；I-PAR-35 到 I-PAR-38 | `source-guide/Infinity.md:101` 指向 `SQLParser::Parse` | 部分覆盖 | 入口指对了。没有告诉学生 `parser.cpp` 的一万行是机器生成的，不要去读。 | 在同一段加一句，并列出不需要阅读的生成文件。 | P2 |
| N06 | 语法树节点的设计：语句基类与类型标签、表达式节点、向量查询和融合查询在语法树里的表示 | — | I-PAR-26 到 I-PAR-34、I-PAR-45 到 I-PAR-56 `src/parser/statement/`、`src/parser/expr/` | 检索为零 | 完全缺失 | 依赖 N02。 | 完成 N02 后，在源码导读里列出 `KnnExpr`、`FusionExpr`、`SearchExpr` 三个类各自保存了什么。 | P2 |
| N07 | Infinity 的三套语法（完整 SQL、单个表达式、全文查询串）各自的用途 | — | I-GEN-03；I-PAR-39 到 I-PAR-44 | 检索为零 | 完全缺失 | 学生会在 `src/parser/` 看到三组 `.y` 和 `.l` 文件而不知道区别。 | 在源码导读里加一张三行的表。 | P3 |

## 二、类型系统、表达式与函数

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| N08 | 数据库的类型系统：逻辑类型枚举，带参数的类型（向量的元素类型与维度），SQL 类型到 C++ 存储类型的映射 | H-DB-08 `src/core/api.cppm:40`–`57`、`68` | I-TYP-01、I-TYP-02、I-TYP-04、I-TYP-07、I-TYP-09 `src/parser/type/logical_type.h` | 检索「类型系统」「LogicalType」为零；第 12 章的类型写死 | 完全缺失 | 「列的类型是一个运行时的值」这个概念没有出现（另见 L 文件 Schema 一行）。 | 与 L22 合并：用一个 `enum class ColumnType { Int, Float, Vector }` 加维度字段描述一列。 | P2 |
| N09 | 绑定后的表达式树：列引用、常量、函数调用、子查询；表达式求值按节点类型分派 | H-DB-56 `src/core/filter_impl.cpp:54`（过滤条件的求值） | I-EXP-01、I-EXP-03、I-EXP-05；I-EXE-26 `src/executor/expression/expression_evaluator_impl.cpp` | `11-frameworks/query/filter_text.cpp` 的条件只能是「小于某个数」，讲义 `:52` 的思考题点出了符号没有被使用 | 部分覆盖 | 没有「把条件表示成一棵树，再对每一行求值」的例子。 | 在 N02 的 `tree.cpp` 后加一个 `evaluate(node, row)` 函数，对四行数据求值。 | P2 |
| N10 | 函数注册与重载选择：按参数类型在目录里找函数，类型不完全匹配时按转换代价选最便宜的一个 | — | I-FUN-01、I-FUN-02、I-FUN-06、I-FUN-07、I-FUN-09、I-FUN-10、I-FUN-11、I-FUN-17 到 I-FUN-21 | 检索为零 | 完全缺失 | 属于 SQL 引擎的内部机制。 | 第一遍跳过，在源码导读标注 `src/function/` 第一遍不读。 | P3 |
| N11 | 聚合函数的状态对象 | — | I-FUN-12 到 I-FUN-15 | 检索「聚合」为零 | 完全缺失 | 同上。 | 第一遍跳过。 | P3 |

## 三、绑定、逻辑计划与优化

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| N12 | 逻辑计划与物理计划的区别：前者说「要做什么」，后者说「用什么办法做」 | — | I-PLN-01、I-PLN-03、I-PLN-16、I-PLN-18；I-EXE-14 | `11-frameworks/README.md:25`；`:54`–`64`（查询上下文里五处调用的导读表） | 基本覆盖 | 定义清楚，也给了真实入口。两种计划都没有代码形态的例子，学生只见过名字。 | 新增 `11-frameworks/query/plan.cpp`：逻辑计划是 `Filter(Scan)` 两个节点，物理计划根据一个布尔开关选择「逐行扫描」或「用排好序的数组二分」，打印选中的办法。 | P1 |
| N13 | 绑定：把语法树里的名字对应到真实的表和列，找不到时报错；名字的作用域（子查询里向外层找） | — | I-PLN-06 到 I-PLN-13 `src/planner/bind_context.cppm`；I-EXP-03 | `11-frameworks/README.md:52` 一句「还要检查表和列是否存在」 | 仅有提及 | 没有例子。 | 在 N02 的 `tree.cpp` 后加一步：用 `std::unordered_map<std::string, int>` 把列名换成列下标，名字不存在时打印错误。 | P2 |
| N14 | SQL 各子句的逻辑执行顺序与关系代数的基本算子（扫描、过滤、投影、连接、聚合、排序、限制） | — | I-PRE-23；I-PLN-18、I-PLN-21 | 检索「关系代数」「投影」为零；课程只有过滤 | 完全缺失 | 课程读者没有数据库课程背景。不知道这七个词，逻辑算子类型枚举就只是一串名字。 | 在第 11 章第 1 节开头加一张七行的表：算子名、它做什么、对应的 SQL 子句、Infinity 里的类名。 | P2 |
| N15 | 向量查询在计划里的表示：MATCH VECTOR 生成近邻扫描节点，多路召回生成融合节点 | H-DB-57 `src/core/table_impl.cpp:543`–`618`（没有计划层，直接在表里执行） | I-PLN-19、I-PLN-20 `src/planner/bound_select_statement_impl.cpp`；I-PAR-27、I-PAR-30 | `source-guide/Infinity.md` 第 5 节与第 4 节分别讲了查询入口和索引，没有把两者在计划层连起来 | 部分覆盖 | 学生不知道一条向量查询最终变成了哪个算子类。 | 在源码导读第 5 节加一句：向量查询对应 `LogicalKnnScan` 与 `PhysicalKnnScan`，融合对应 `PhysicalFusion`。 | P2 |
| N16 | 优化规则：列裁剪、延迟加载、用索引扫描替换表扫描、过滤条件拆分、粗过滤 | — | I-OPT-01 到 I-OPT-13 `src/planner/optimizer_impl.cpp` | `11-frameworks/README.md:21`、`:60`；`11-frameworks/query/lazy.cpp`；`source-guide/Infinity.md:103` | 基本覆盖 | 延迟加载有一个能运行的例子，列裁剪在导读里点了名。「优化就是把一棵计划树改写成另一棵等价的树」这句总括没有说。 | 在第 11 章讲 `lazy.cpp` 的位置加这一句，并指向 N12 的 `plan.cpp`。 | P3 |
| N17 | 子查询去关联 | — | I-PRE-24；I-PLN-22 到 I-PLN-25 | 检索「子查询」为零 | 完全缺失 | 属于 SQL 引擎的高级主题，与向量检索无关。 | 第一遍跳过。 | P3 |

## 四、物理执行与调度

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| N18 | 算子：一个带统一执行接口的对象，接收一批数据、产出一批数据 | — | I-EXE-01、I-EXE-02、I-EXE-04、I-EXE-24 `src/executor/physical_operator.cppm` | `11-frameworks/README.md:20`、`:25`；`11-frameworks/query/operator.cpp` | 基本覆盖 | 有一个过滤算子对象和一次 `execute` 调用。只有一个算子，没有基类和虚函数，看不出「统一接口」的意义。 | 在 `operator.cpp` 里加一个 `Limit` 算子，两者继承同一个基类，放进 `std::vector<std::unique_ptr<Operator>>` 依次执行。 | P2 |
| N19 | 执行模型：一次取一行的迭代器模型（火山模型）、一次处理一批的向量化执行、由数据源往下游推的管线模型 | — | I-PRE-25；I-EXE-01、I-EXE-05、I-EXE-06 | 检索「火山」「管线」「向量化执行」为零 | 完全缺失 | Infinity 是推模型加批处理。学生不知道有不同的模型，就看不懂为什么 `Execute` 返回一个布尔值表示「是否还有后续」。 | 在 N18 的例子后加半页文字和一张对照表，三种模型各用一句话说明数据由谁驱动、一次处理多少。 | P1 |
| N20 | 数据块：算子之间传递的单位，是若干列向量的集合，默认一块 8192 行 | — | I-EXE-06 `src/executor/operator_state.cppm`；I-STO-01、I-STO-11、I-STO-13 | `11-frameworks/query/operator.cpp` 的「一批」是一个 `std::vector<int>`；`source-guide/Infinity.md` 写入一节提到数据块 | 部分覆盖 | 批只有一列。没有「一批是多列等长的数组」的结构。 | 在 N18 的例子里把批改成 `struct Batch { std::vector<int> c1; std::vector<float> c2; };`，过滤时两列一起筛。 | P1 |
| N21 | 把计划拆成片段，片段之间用队列连接；数据源、汇与合并算子 | — | I-EXE-07 到 I-EXE-12、I-EXE-15；I-SCH-01、I-SCH-04、I-SCH-05、I-SCH-07 | `source-guide/Infinity.md:105` 一句（把执行计划拆成片段并创建任务） | 仅有提及 | 没有解释为什么要拆、在哪里拆。 | 在源码导读第 5 节加一张图：两个扫描任务各自产出前 k 名，汇入一个队列，由合并任务取出。 | P2 |
| N22 | 任务调度：固定数量的工作线程各有一个阻塞队列，任务暂时没有输入时让出线程，用终止任务让线程退出 | — | I-SCH-08 到 I-SCH-13、I-SCH-15、I-SCH-16；I-SCH-03、I-SCH-06 | `source-guide/Infinity.md:105`–`107`；第 8 章有阻塞队列与工作线程的练习（并发本身由另一份矩阵负责） | 基本覆盖 | 导读指对了 `WorkerLoop` 与阻塞队列，并且第 8 章有对应的基础练习。「任务没有输入时先退出、以后重新入队」这一点没有讲。 | 在导读同一段加两句说明。 | P3 |
| N23 | 并行扫描：多个任务用原子自增领取下一个待扫描的数据块，各自得到前 k 名后再合并 | H-DB-49（离线并行建图用同样的领取方式） | I-EXE-19 `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp`；I-EXE-18；I-IDX-50 | `source-guide/Infinity.md` 第 5 节讲了合并两批结果；第 8 章有原子变量练习 | 部分覆盖 | 没有把「原子计数器分发工作」与「各自取前 k 名再合并」连成一个例子。 | 在第 10 章 `top_k.cpp` 后加一个两线程的变体：两个线程从 `std::atomic<int>` 领取块号，各自维护一个堆，最后合并。 | P2 |
| N24 | 连接、聚合等关系算子的执行 | — | I-EXE-13、I-EXE-16、I-EXE-17、I-EXE-25 | 检索为零 | 完全缺失 | Infinity 自身对连接的支持也不完整（哈希连接的执行体为空）。 | 第一遍跳过。 | P3 |
| N25 | 查询剖析与 `EXPLAIN` | — | I-PLN-05；I-MAIN-13；I-TST-04 | 检索 `EXPLAIN` 为零 | 完全缺失 | `EXPLAIN` 是学生验证「我的查询走了哪个算子」的最直接手段。 | 在源码导读里加一条 `.slt` 测试文件的路径，让学生对照 `EXPLAIN` 的期望输出读计划。 | P2 |

## 五、进程入口与服务层

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| N26 | 接口全貌：服务对外提供哪些调用（建库建表、写入、删除、查询、快照、统计） | H-DB-01 `proto/hector/v1/hector.proto:11`–`25`；H-DB-02 | I-NET-04 `thrift/infinity.thrift` | `source-guide/Hector.md` 第一节用三个点的例子走了一遍建表、写入、查询；`11-frameworks/rpc/lookup.proto` 只有一个调用 | 基本覆盖 | 导读带学生看了主要调用。没有一张列出全部 14 个调用的清单。 | 在 `source-guide/Hector.md` 加一张表，把 14 个调用分成四组。 | P3 |
| N27 | 服务层只做三件事：把请求转换成内部类型、调用核心、把结果或错误转换成响应 | H-DB-03 `src/server/hector_service.cpp:91`–`100`；H-DB-04 `src/server/proto_convert.cpp:138`–`154` | I-NET-01、I-NET-02 `src/network/infinity_thrift_service_impl.cpp` | `source-guide/Hector.md:153`；`11-frameworks/rpc/service.cpp` 直接在服务方法里完成计算 | 部分覆盖 | 导读准确描述了三步。课程自己的服务例子没有体现这个分层（见 J16）。 | 与 J16 合并处理。 | P1 |
| N28 | 带路径的校验错误：错误信息指出是请求里的哪个字段、第几行出了问题 | H-DB-04 `src/server/proto_convert.cpp:168`–`180`；H-DB-14；H-TST-04（`HasSubstr("rows[1]")`） | — | 检索为零 | 完全缺失 | 属于接口设计的细节。 | 在 J03 的 `StrCat` 练习里把错误信息写成 `rows[1].point: 维度应为 4`。 | P3 |
| N29 | 服务进程的启动顺序与优雅关闭：屏蔽信号、专门的线程等待信号、收到后调用 `Shutdown`、主线程等待服务结束后按相反顺序释放资源 | H-DB-05 `src/server/main.cpp:49`–`97`；H-PRE-14；H-DEP-12（`sigaction`、`pthread_sigmask`、`sigwait`） | I-MAIN-09、I-MAIN-10、I-MAIN-12 `src/bin/infinity_main.cpp`；I-NET-06；I-PRE-19 | `source-guide/Hector.md:155` 一段；`11-frameworks/rpc/call.cpp` 在同一个函数里启动后立即 `Shutdown`；检索「信号」在课程正文中为零 | 仅有提及 | 课程没有一个会一直运行、等别人让它停下的程序。学生没有按过 Ctrl+C 让自己写的服务正常退出，也不知道直接被杀掉时析构函数不会执行、日志可能没有同步。 | 在 J19 的 `listen.cpp` 基础上加一个版本：主线程用 `sigwait` 等待 `SIGINT`，收到后调用 `server->Shutdown()`，打印「已停止」再退出。讲义说明如果不处理信号，进程会在任意位置被终止。 | P1 |
| N30 | 分阶段初始化与全局上下文：配置、日志、存储、调度器、网络服务按顺序启动，按相反顺序关闭 | H-DB-05 | I-MAIN-03 到 I-MAIN-08、I-MAIN-11、I-MAIN-14 `src/main/infinity_context_impl.cpp` | `source-guide/Infinity.md:91`–`93` | 基本覆盖 | 导读指出了入口、配置和日志的位置。没有列出初始化顺序。 | 在同一处加一个五行的编号列表。 | P3 |
| N31 | 会话：一个连接对应一个会话对象，事务挂在会话上 | — | I-MAIN-01、I-MAIN-02；I-NET-02、I-NET-03 | `source-guide/Infinity.md:135` 提到请求里有会话编号 | 仅有提及 | 没有解释会话的作用。 | 在同一段加两句话。 | P3 |
| N32 | 消息大小上限与客户端分块上传 | H-DB-06；H-TST-14 | — | 检索为零 | 完全缺失 | 见 J23。 | 与 J23 合并处理。 | P3 |

## 六、网络协议

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| N33 | 远程过程调用的基本模型：客户端像调用函数一样发请求，框架负责编码、传输和解码 | H-PRE-28；H-DEP-07 | I-PRE-21；I-NET-01、I-NET-04 | `11-frameworks/README.md:66`–`164` | 完整覆盖 | 无 | 无 | — |
| N34 | Infinity 的三个入口：Thrift、HTTP、PostgreSQL 线协议，各自由谁使用 | — | I-NET-01、I-NET-07、I-NET-13、I-NET-14、I-NET-16；I-TST-10 | `source-guide/Infinity.md:135` | 基本覆盖 | 三个入口的文件都指出了。没有说明 Python 客户端走 Thrift、sqllogictest 走 PostgreSQL 协议，所以学生不知道该先读哪一个。 | 在同一段加一张三行的表：入口、谁在用、第一遍是否需要读。 | P3 |
| N35 | TCP 套接字的基本概念：监听、接受连接、读写字节流；网络字节序与主机字节序的转换 | — | I-PRE-20；I-NET-10、I-NET-11、I-NET-12 `src/network/buffer_reader_impl.cpp`；`pg_server_impl.cpp` | 检索「套接字」`socket`「网络字节序」为零；第 9 章讲了小端编码 | 完全缺失 | Infinity 的 PostgreSQL 协议实现直接读写套接字。学生学过小端，但不知道网络协议约定用大端。 | 在第 9 章小端编码一节末尾加一个对照：同一个整数按大端写出来的字节顺序，并说明网络协议通常用大端。不要求写套接字程序。 | P2 |
| N36 | 定长头加变长体的协议帧：先读消息类型和长度，再按长度读消息体 | — | I-PRE-20；I-NET-07、I-NET-08、I-NET-09 `src/network/pg_protocol_handler_impl.cpp` | 检索为零 | 完全缺失 | 与 L 文件的日志记录布局是同一个思路。 | 在 L12 的练习讲义里加一句：网络协议也用这种布局，并指向 `pg_message.cppm`。 | P3 |
| N37 | Boost.Asio 的同步读写接口 | — | I-NET-10、I-NET-15；I-CMK-28 | `source-guide/Infinity.md:135` 一句（PostgreSQL 协议的服务用 Boost.Asio 接收连接） | 仅有提及 | 只在 PostgreSQL 协议这一个入口里使用，认得库名即可。 | 在 J31 的第三方库表里加一行。 | P3 |
| N38 | 嵌入式用法与 Python 绑定 | H-DEP-13 | I-NET-16、I-NET-17 | 检索为零 | 完全缺失 | 不属于 C++ 主线。 | 可跳过。 | P3 |
