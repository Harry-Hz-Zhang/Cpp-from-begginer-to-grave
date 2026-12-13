# L　存储与事务：覆盖矩阵

结论：第 9 章用十几个二三十行的小程序把列存、行号、小端编码、可见性、日志、检查点与重放的「概念模型」讲通了，学生能说出每个词的含义；但课程没有一处把字节可靠地写到磁盘上，校验和、撕裂写、原子改名、组提交、事务冲突、缓冲池淘汰、RocksDB 这些两个工程存储层的真实做法几乎都没有出现，所以学生读得懂第 9 章，却读不懂 `file_wal_impl.cpp` 和 `wal_manager_impl.cpp`。

本文件共 57 行。状态计数（脚本从下表数出）：完整覆盖 7，基本覆盖 6，部分覆盖 10，仅有提及 10，完全缺失 24，存在错误 0，暂时无法验证 0。优先级计数：P0 1，P1 16，P2 19，P3 14。

读表说明：各列含义与 `H-编译链接与工程组织.md` 相同。审核基线是修订前快照。Infinity 清单在这个领域条目很细，下表按家族合并，合并行在证据列保留了全部被合并的编号。

## 一、文件与持久化的前置知识

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L01 | 用 C 标准库读写文件：`tmpfile`、`fwrite`、`fread`、`fseek`、文本模式与二进制模式 | H-DEP-12（`fileno`） | — | `09-storage/README.md:54`–`72`；`09-storage/files/text.cpp`、`file.cpp` | 完整覆盖 | 无 | 无 | — |
| L02 | 文件写入的三层缓冲：程序自己的缓冲、操作系统的页缓存、磁盘；`fflush`、`fsync` 与 macOS 上的 `fcntl(F_FULLFSYNC)` 各自把数据推到哪一层 | H-PRE-08；H-DB-20 `src/core/engine_impl.cpp:160`–`165`；H-DEP-12 | I-PRE-18；I-WAL-09 `src/storage/wal/wal_manager_impl.cpp:264`；I-WAL-10 `src/storage/wal/wal_manager.cppm:142` | `09-storage/README.md:145` 一句「请求系统同步到持久存储」；`source-guide/Hector.md` 提到 `fsync` 一次；`09-storage/README.md:174` 自述「无法验证断电后哪些字节还能保留」 | 仅有提及 | 「先落盘再生效」是预写日志成立的前提，而课程里没有任何程序调用过 `fflush` 或 `fsync`，也没有解释 `fwrite` 返回以后数据其实还在内存里。这是整个存储领域最关键的缺口。 | 新增 `09-storage/files/durable.cpp`：写一条记录后依次调用 `fflush`、`fsync(fileno(f))`，讲义配一张三层示意图，逐层说明进程崩溃、系统崩溃、断电时各层的数据是否还在；再说明 macOS 上 `fsync` 不保证写到盘片，Hector 因此改用 `F_FULLFSYNC`。 | P0 |
| L03 | POSIX 文件接口：`open` 与打开标志、文件描述符、`read`、`write`、`close`、`errno` | H-PRE-11；H-DEP-12 `src/storage/file_wal_impl.cpp` | I-PRE-18；I-IO-06 `src/storage/io/virtual_store_impl.cpp:131` | 检索 `errno`、「文件描述符」为零 | 完全缺失 | 两个工程的存储层都直接用 POSIX 接口。学生只见过 `FILE*`。 | 在 L02 的练习里改用 `open` 加 `O_WRONLY`、`O_CREAT`、`O_APPEND`，失败时打印 `std::strerror(errno)`，讲义用一张表对照 `FILE*` 接口与描述符接口。 | P1 |
| L04 | 先写临时文件再 `rename`：重命名是原子操作；目录本身也需要同步 | H-PRE-09；H-DB-26 `src/storage/file_wal_impl.cpp:552`–`583` | I-IO-01；I-BG-08 `src/storage/new_txn/new_txn_data_impl.cpp:212` | `source-guide/Hector.md:139` 一句；`09-storage/recovery/checkpoint.cpp` 假设检查点一次写完 | 仅有提及 | 第 9 章的检查点例子默认「保存要么全有要么全无」，没有说明怎样做到。 | 新增 `09-storage/recovery/publish.cpp`：把检查点写进 `data.tmp`，同步后 `std::rename` 成 `data`；再让学生把 `rename` 之前的一行改成提前退出，观察旧文件完好。 | P1 |
| L05 | 撕裂写：崩溃时一条记录可能只写了一半，读的时候必须能认出来 | H-PRE-10；H-DB-21 `src/storage/file_wal_impl.cpp:120`–`183`、`398`–`402` | I-WAL-06 `src/storage/wal/wal_entry_impl.cpp:2233` | 检索「撕裂」「截断」为零 | 完全缺失 | 课程的日志文件永远是完整的。 | 在 `log_file.cpp` 后加一个实验：写完三条记录后把文件截短 3 个字节，读回时发现最后一条长度不足，只重放前两条并打印一行说明。 | P1 |
| L06 | 校验和与 CRC32C：为什么要有、放在记录的哪里、怎样验证 | H-PRE-07；H-DB-16；H-DEP-04 `src/storage/file_wal_impl.cpp:55`、`254` | I-WAL-02 `src/storage/wal/wal_entry.cppm:882`；I-WAL-05 `src/storage/wal/wal_entry_impl.cpp:2210` | `source-guide/Hector.md:139` 一句（校验值可以帮助发现字节损坏）；`source-guide/Infinity.md:143` 提到一次；第 9 章正文和示例里检索「校验」为零 | 仅有提及 | 两个工程的每条日志都带校验和，课程没有任何一个例子计算或验证过它。没有它，L05 只能发现「长度不够」，发现不了「中间有字节坏了」。 | 在 L05 的实验基础上给每条记录追加 4 字节校验值（先用所有字节求和这种最简单的算法讲清思路，再说明真实工程用 CRC32C），改坏一个字节后观察校验失败。 | P1 |
| L07 | 内存映射文件 `mmap` 与 `munmap`：把文件内容当作一段内存来读 | H-PRE-12；H-DEP-12 | I-PRE-18；I-BUF-14 `src/storage/new_txn/new_txn_data_impl.cpp:2281`；I-BUF-15 | 检索 `mmap` 为零 | 完全缺失 | Hector 读日志段、Infinity 读封存的块都用内存映射。 | 新增 `09-storage/files/map.cpp`：把一个存有四个整数的文件映射进来，用 `std::span<const std::byte>` 包住再解码，最后 `munmap`。 | P1 |
| L08 | 文件锁 `flock`：防止两个进程同时打开同一个数据目录 | H-PRE-13；H-DB-29 `src/core/engine_impl.cpp:34`–`35`、`76`–`84` | — | 检索 `flock` 为零 | 完全缺失 | 只在 Hector 的引擎启动处用到一次。 | 在 `source-guide/Hector.md` 讲引擎启动的位置加两句话即可。 | P2 |
| L09 | 对象存储（S3 协议）与本地文件系统的差别，虚拟文件系统抽象 | — | I-PRE-35；I-IO-02、I-IO-03、I-IO-04、I-IO-05 `src/storage/io/virtual_store_impl.cpp:555`；I-KV-07 | 检索「对象存储」为零 | 完全缺失 | 只影响 Infinity 的持久化管理器。 | 第一遍可跳过。在 `source-guide/Infinity.md` 标注 `persistence/` 目录第一遍不读。 | P3 |

## 二、二进制编码

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L10 | 字节序与小端编码：用移位和掩码把整数拆成字节、再拼回来 | H-PRE-02；H-DB-16；H-TST-12 `tests/storage/byte_io_test.cpp:49`–`52` | I-PRE-20 | `09-storage/README.md:74`–`93`；`09-storage/binary/encode.cpp`、`decode.cpp` | 完整覆盖 | 无 | 无 | — |
| L11 | 游标式读取：读函数通过引用参数推进偏移，并在越界时报错 | H-DB-18 `src/core/wal_codec.cppm:53`–`64` | I-STO-16 `src/parser/type/serialize.h:98` | `09-storage/README.md:95`–`109`；`09-storage/binary/decode.cpp` | 基本覆盖 | 游标引用讲得很清楚。解码函数没有检查剩余字节数是否足够，而真实工程的读函数必须检查并返回错误。 | 给 `decode.cpp` 的读函数加一个长度检查，不足时返回 `std::optional` 的空值。 | P2 |
| L12 | 载荷编码：类型标签加长度前缀（先写一个字节表示类型，再写长度，再写内容），变长字符串与数组的写法 | H-DB-18 `src/core/wal_codec.cppm:17`–`24`、`53`–`64` | I-WAL-01；I-WAL-08 `src/storage/wal/wal_entry.cppm:222`；I-STO-16 | 检索「长度前缀」「标签」为零；课程的记录都是定长整数 | 完全缺失 | 真实日志里一条记录可能是建表、插入或删除，长度各不相同。课程的定长记录回避了这个问题。 | 新增 `09-storage/binary/tagged.cpp`：定义 `Insert` 与 `Delete` 两种记录，编码为「1 字节类型、4 字节长度、内容」，解码时按类型分支。 | P1 |
| L13 | 定长头加变长体、整条记录先在内存里编码好再一次写出 | H-DB-16 `src/storage/file_wal_impl.cpp:50`–`51`、`466`–`473`；H-DB-19 | I-WAL-03 `src/storage/wal/wal_entry.cppm:888`；I-WAL-04；I-PRE-20 | 检索为零 | 完全缺失 | 这是 L05 与 L06 能成立的写入方式。 | 并入 L12 的练习：先把一条记录编码进 `std::vector<std::byte>`，再调用一次 `fwrite`。讲义说明分两次写会增加撕裂的机会。 | P2 |
| L14 | 魔数与格式版本：文件开头的固定字节，用来认出文件类型和格式版本；旧格式兼容 | H-DB-17 `src/storage/file_wal_impl.cpp:46`–`47`、`65`；H-DB-24 | I-STO-07 | 检索「魔数」为零 | 完全缺失 | 学生用十六进制查看两个工程的数据文件时，最先看到的就是魔数。 | 在 L12 的文件开头写 4 字节 `"LOG1"`，读取时先核对。 | P2 |
| L15 | 尾部重复记录长度，从后往前读日志 | — | I-WAL-06；I-WAL-07 `src/storage/wal/wal_entry_impl.cpp:2450` | 检索为零 | 完全缺失 | Infinity 恢复时倒着找最近的检查点，依赖这个布局。 | 在讲 L20 恢复流程时用一张图说明即可，不需要练习。 | P3 |
| L16 | 把结构体按内存布局直接拷贝到文件（`memcpy` 整个头部）及其前提：平凡可拷贝、对齐、同一种字节序 | — | I-WAL-04 `src/storage/wal/wal_entry_impl.cpp:2195`；I-MVCC-08；I-PRE-09 | `03-memory/view/bytes.cpp` 讲了按字节查看对象；第 9 章没有把它用于文件 | 部分覆盖 | 没有说明 Infinity 的这种写法和 Hector 逐字段编码各有什么代价。 | 在第 9 章第 4 节末尾加一段对比：逐字段编码与平台无关，整体拷贝更快但依赖布局。 | P2 |
| L17 | 位图与列的序列化格式 | H-DB-30 `src/common/bitmap_impl.cpp:94`–`102` | I-STO-08 `src/storage/new_txn/new_txn_data_impl.cpp:983` | `02-syntax/bits/bitmap.cpp` 讲了位图本身；没有序列化 | 部分覆盖 | 位图怎样写进文件没有讲。 | 可选。在 L12 之后加一道练习题。 | P3 |

## 三、存储布局与目录

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L18 | 行存与列存的区别，每列一个连续数组 | H-DB-10 `src/core/columns.cppm:26`–`94` | I-PRE-30；I-STO-05 `src/storage/catalog/meta/column_meta_impl.cpp:56` | `09-storage/README.md:9`–`28`；`09-storage/layout/columns.cpp` | 完整覆盖 | 无 | 无 | — |
| L19 | 只追加的存储与逻辑删除（墓碑位图）的取舍 | H-PRE-19；H-DB-10；H-DB-11 `src/core/table.cppm:112`；`src/common/bitmap.cppm:50` | I-MVCC-02 `src/storage/catalog/meta/block_version.cppm:83` | `10-search/` 的过滤练习用了 `deleted` 标记；`09-storage/README.md:117` 用删除时刻表达删除 | 基本覆盖 | 两种表达删除的方式都出现了，但没有一处明确说「不真的抹掉数据，只做标记，空间以后再回收」以及这样做的原因。 | 在第 9 章第 5 节加一段说明并指向 Hector 的 `tombstones_`。 | P2 |
| L20 | 行号：全局行号拆成「块号加块内偏移」（除法取余，或右移加掩码） | H-DB-09 `src/common/types.cppm:12`、`17` | I-STO-01 `src/common/default_values.cppm:69`；I-STO-02 `src/storage/new_txn/new_txn_data_impl.cpp:1869` | `09-storage/README.md:30`–`38`；`09-storage/layout/row_id.cpp` | 基本覆盖 | 课程用除法和取余。Infinity 因为块大小是 2 的幂而用右移和按位与，这一步等价变换没有点出。 | 在 `row_id.cpp` 旁加两行注释与一句讲义：容量是 8192 时，`row / 8192` 等于 `row >> 13`。 | P2 |
| L21 | 数据层级：库、表、段、块、列；段写满后封存；容量常量 | H-DB-07 `src/core/core.cppm:145`；`src/core/table.cppm:122`–`123` | I-STO-01、I-STO-03、I-STO-04 `src/storage/catalog/meta/block_meta_impl.cpp:215` | `09-storage/README.md:30`–`38` 只有「块」一层；`12-mini-engine/` 只有一张表 | 部分覆盖 | 没有「库里有多张表」的目录，也没有「段」这一层和封存的概念。 | 在第 12 章加一个可选扩展：用 `std::map<std::string, Table>` 表示一个库；在 `source-guide/Infinity.md` 画出库、表、段、块、列的五层示意图。 | P1 |
| L22 | Schema 与列类型：列名、类型、向量维度；写入时按 Schema 校验 | H-DB-08 `src/core/api.cppm:40`–`57`、`68`；H-DB-14 `src/core/table_impl.cpp:34`–`37`、`46`–`55` | I-TYP 一节（由 N 文件负责类型系统） | `12-mini-engine/include/mini/table.h:10`、`26`–`29`（行固定为一个整数标签加 `std::array<float, 4>`） | 部分覆盖 | 课程的表结构写死在类型里，没有「表的结构是运行时数据」这个概念。维度由数组类型固定，所以也不存在写入校验（例如维度不一致）这一步。 | 在第 12 章加一个可选扩展：把 `Point` 换成 `std::vector<float>`，建表时传入维度，`Table::add` 发现维度不符时返回错误；讲义说明 Hector 的 Schema 是一个列描述的数组。 | P1 |
| L23 | 主键到行号的映射，重复主键的处理，容量上限 | H-DB-09 `src/core/table.cppm:118` | I-KV-13 | `12-mini-engine/include/mini/table.h:26`–`29`（行有 `label` 字段，但它只用于过滤，允许重复） | 部分覆盖 | 没有「按主键找到行」的哈希表，也没有重复主键的处理。 | 在第 12 章加一个 `std::unordered_map<int, std::size_t>`，让 `add` 拒绝重复标签，并支持按标签删除。 | P2 |
| L24 | 变长数据的存法：短字符串内联，长字符串放外置缓冲，用偏移定位 | — | I-STO-06、I-STO-09 `src/parser/type/complex/varchar.h:53`；I-STO-10；I-PRE-30 | 检索为零 | 完全缺失 | 只影响 Infinity 的列向量。 | 在 `source-guide/Infinity.md` 加三句话说明即可。 | P3 |
| L25 | 空值位图 | — | I-STO-08、I-STO-12、I-STO-15；I-PRE-30 | 检索「空值」为零 | 完全缺失 | Infinity 每个列向量都带空值位图。 | 在 `02-syntax/bits/bitmap.cpp` 的讲解后加一句应用场景。 | P3 |
| L26 | 列向量与选择向量（批处理的数据载体） | — | I-STO-11 `src/storage/column_vector/column_vector.cppm:52`；I-STO-13；I-STO-14 | 检索为零 | 完全缺失 | 这是 Infinity 执行层传递数据的基本单位（另见 N 文件 DataBlock 一行）。 | 与 N 文件对应行合并处理。 | P2 |
| L27 | 统计信息（行数、删除数、索引状态） | H-DB-60 `src/core/api.cppm:150`–`159` | — | 检索为零 | 完全缺失 | 属于外围功能。 | 可跳过。 | P3 |

## 四、预写日志、检查点与恢复

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L28 | 预写日志的基本思想：先把修改记进日志，再改数据；重启时按日志把修改重做一遍 | H-PRE-18；H-DB-15 `src/storage/storage.cppm:31`–`48` | I-PRE-27；I-WAL-01 `src/storage/wal/wal_entry.cppm:42` | `09-storage/README.md:133`–`145`；`09-storage/recovery/wal.cpp` | 基本覆盖 | 概念讲清了，三个例子能运行。日志是一个 `std::vector`，讲义自己也说明了它在进程退出后会消失。 | 完成 L02 的练习后，把 `wal.cpp` 的讲解指向那个真正写文件的版本。 | P2 |
| L29 | 日志序号（LSN）：每条记录一个递增编号；读取时检查编号连续 | H-PRE-18；H-DB-22 `src/storage/file_wal_impl.cpp:196`–`208` | I-TXN-13；I-WAL-14 `src/storage/wal/log_file_impl.cpp:89`（Infinity 用提交时间戳充当序号） | `09-storage/README.md:162`–`172`；`09-storage/recovery/log_file.cpp`（每行第一个数是日志序号） | 基本覆盖 | 有序号，也用它决定从哪里开始重放。没有「序号断档说明日志损坏」的检查。 | 在 `log_file.cpp` 读循环里加一句：本条序号不等于上一条加一时停止并报告。 | P2 |
| L30 | 持久化保证的顺序：追加日志、同步到磁盘、修改内存、对读者发布，四步不能调换 | H-DB-20 `src/core/engine_impl.cpp:160`–`165`、`271`–`277`；H-DB-12；H-TST-08 `tests/core/engine_test.cpp:155`、`216` | I-WAL-11 `src/storage/wal/wal_manager_impl.cpp:361`；I-TXN-14、I-TXN-15 | `09-storage/README.md:145` 一句；`source-guide/README.md:27` 让学生在纸上标出「日志已写完、行数还没公布」的瞬间 | 部分覆盖 | 源码导读提出了正确的问题，但课程里没有一个程序包含这四步，也没有演示调换顺序的后果。 | 新增 `09-storage/recovery/order.cpp`：一个 `write(value)` 函数依次执行四步并打印步骤名；讲义用一张表说明在每两步之间崩溃时，重启后读者会看到什么。 | P1 |
| L31 | 检查点：记下「数据文件已经包含到第几条日志」，重启时只重放之后的日志 | H-PRE-18；H-DB-27 `src/core/snapshot_impl.cpp:22`–`33` | I-WAL-16、I-WAL-17 `src/storage/wal/wal_manager_impl.cpp:649`、`673`；I-WAL-21、I-WAL-25 | `09-storage/README.md:137`–`158`；`09-storage/recovery/checkpoint.cpp`、`replay.cpp` | 完整覆盖 | 无 | 无 | — |
| L32 | 重放的幂等性：同一条日志重放两次结果不变；重放过程本身不再写日志 | H-PRE-18；H-DB-28 `src/core/engine_impl.cpp:106`–`116`、`118`–`151` | I-WAL-18 `src/storage/wal/wal_manager_impl.cpp:725`；I-WAL-19 | `source-guide/Hector.md:141` 一句（重启时不会把日志再写一遍）；检索「幂等」为零 | 仅有提及 | 课程的日志记录的是「新值」，天然可以重放多次，但讲义没有点出这个性质，也没有对比「加一」这种不能重放两次的记录。 | 在 `replay.cpp` 后加一个实验：把日志内容从「设为 9」改成「加 3」，重放两次，观察结果错误，再引出幂等这个词。 | P2 |
| L33 | 快照文件：内容、布局、校验 | H-DB-25 `src/storage/file_wal_impl.cpp:52`、`246`–`324`；H-DB-27 | I-BG-09 `src/storage/common/snapshot_info.cppm:120` | `source-guide/Hector.md:140` 一句；课程的检查点只保存一个整数 | 仅有提及 | 没有「把整张表写成一个文件」的例子。 | 在第 12 章加一个可选扩展：`Table::save(path)` 与 `Table::load(path)`，文件开头写行数。 | P2 |
| L34 | 快照的原子发布顺序：写临时文件、同步、改名、同步目录、最后才删除旧日志 | H-DB-26 `src/storage/file_wal_impl.cpp:552`–`583` | I-WAL-13、I-WAL-20、I-WAL-22、I-WAL-23、I-WAL-24 | `source-guide/Hector.md:140` 一句 | 仅有提及 | 步骤的顺序和「为什么最后才删日志」没有展开。 | 在 L04 的练习后加一张步骤表，说明每一步之后崩溃时磁盘上有什么、能否恢复。 | P1 |
| L35 | 日志按大小切段，旧段的回收 | H-DB-23 `src/storage/storage.cppm:57` | I-WAL-13 `src/storage/wal/wal_manager_impl.cpp:305`；I-WAL-14、I-WAL-15 | 检索为零 | 完全缺失 | 课程只有一个日志文件。 | 在 L34 的步骤表后加一句说明即可。 | P3 |
| L36 | 崩溃恢复的完整流程：找到最新的有效快照，加载，重放之后的日志，截断撕裂的尾部 | H-DB-28；H-DB-21 | I-WAL-16 到 I-WAL-20 `src/storage/storage_impl.cpp:303`、`418` | `09-storage/README.md:147`–`158` 用一张表讨论了「检查点与日志缺一份会怎样」 | 部分覆盖 | 讨论的是概念。没有一个程序从磁盘上的两个文件恢复出状态。 | 把 L02、L04、L05 的练习串成一个 `recover.cpp`：启动时读检查点文件，再读日志文件，打印恢复出的值。让学生在不同位置提前退出再重启。 | P1 |
| L37 | 组提交：一次取出一批事务的日志，合并成一次写和一次同步 | — | I-PRE-27；I-WAL-09 `src/storage/wal/wal_manager_impl.cpp:264`；I-TXN-13 | 检索「组提交」为零；`source-guide/Infinity.md:141`–`145` 引导读对应源码 | 仅有提及 | 同步磁盘很慢，所以真实系统要攒一批再同步。课程没有讲这个动机。 | 在第 8 章阻塞队列练习后加一个小实验：写线程一次取出队列里的全部记录，只调用一次同步，打印这一批的条数。 | P1 |
| L38 | 日志落盘后交给后台线程完成提交的后半部分，同一张表的事务保持顺序 | — | I-WAL-11、I-WAL-12 `src/storage/wal/bottom_executor_impl.cpp:76`；I-TXN-14、I-TXN-15、I-TXN-18 | 检索为零 | 完全缺失 | 属于 Infinity 特有的流水线设计。 | 在 `source-guide/Infinity.md` 写入一节加一张三格流程图。 | P2 |
| L39 | 独占数据目录：启动时加文件锁，第二个进程启动失败 | H-DB-29 `src/core/engine_impl.cpp:34`–`35`、`76`–`84`；H-TST-15 | — | 检索为零 | 完全缺失 | 见 L08。 | 与 L08 合并处理。 | P3 |

## 五、事务与多版本

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L40 | 提交与回滚的含义 | H-DB-12 `src/core/table.cppm:31`–`33` | I-TXN-04 `src/storage/new_txn/txn_state.cppm:23`；I-TXN-17 | `09-storage/README.md:111`–`115`；`09-storage/txn/transaction.cpp` | 基本覆盖 | 用局部副本演示了「放弃」与「接受」。讲义自己说明了真实事务还要处理多个写入者和程序中断。 | 无需新增，后续由 L43 补足多个写入者的情况。 | P3 |
| L41 | 事务的四个性质（原子性、一致性、隔离性、持久性，合称 ACID）与隔离级别、快照隔离 | — | I-PRE-26 | 检索「ACID」「隔离级别」「原子性」为零 | 完全缺失 | Infinity 的事务管理器实现的是快照隔离。没有这些词，学生读不懂源码注释和文档。 | 在第 9 章第 5 节开头加一张四行小表，每个性质配第 9 章里已有的一个例子；再用一段话解释快照隔离就是「每个事务按自己开始的时刻读」。 | P1 |
| L42 | 多版本可见性：每行或每个版本带创建时刻与删除时刻，读者按自己的读取时刻判断是否可见 | H-DB-13 `src/common/common.cppm:15`–`34`；`src/core/table_impl.cpp` | I-MVCC-01 到 I-MVCC-04、I-MVCC-06 `src/storage/catalog/meta/block_version.cppm:37`、`83` | `09-storage/README.md:117`–`131`；`09-storage/txn/visibility.cpp`、`versions.cpp` | 完整覆盖 | 无 | 无 | — |
| L43 | Hector 的可见性做法：只追加，用一个「已发布行数」加墓碑位图决定可见范围 | H-DB-11；H-DB-13；H-DB-12 `src/core/table_impl.cpp:36` | — | `10-search/README.md:81`–`85`；`10-search/02-ranking/filter.cpp` | 完整覆盖 | 无 | 无 | — |
| L44 | 开始时间戳与提交时间戳怎样分配，只读事务不推进时钟 | — | I-TXN-01、I-TXN-02、I-TXN-03 `src/storage/new_txn/new_txn_manager_impl.cpp:113`、`202`、`215` | `09-storage/README.md:117`–`131` 的时刻是直接给出的数字 | 部分覆盖 | 时刻从哪里来没有讲。 | 在 `versions.cpp` 的讲解后加一段：真实系统用一个全局递增计数器发放时刻，并指向 Infinity 的 `NewTxnManager`。 | P2 |
| L45 | 用二分查找确定某个时刻可见的行数（`upper_bound` 在「行数随时间增长」的记录上查找） | — | I-MVCC-03 `src/storage/catalog/meta/block_version_impl.cpp`；I-MVCC-06 | `source-guide/Infinity.md:154` 一句 | 仅有提及 | 这是一个很好的把第 5 章二分查找与第 9 章可见性连起来的练习，课程没有做。 | 新增 `09-storage/txn/visible_rows.cpp`：记录 `{时刻, 行数}` 的数组，用 `std::upper_bound` 查某个读取时刻能看到多少行。 | P2 |
| L46 | 写写冲突与提交时的冲突检测（乐观并发控制：先做，提交时再检查有没有人改过同一份数据） | — | I-MVCC-05；I-TXN-06 到 I-TXN-10 `src/storage/new_txn/new_txn_impl.cpp:2086`、`3347`、`3354`、`4150` | 检索「冲突」「乐观」为零 | 完全缺失 | 这是 Infinity 提交流程的第一步，占了 `new_txn_impl.cpp` 很大篇幅。 | 新增 `09-storage/txn/conflict.cpp`：两个事务各自记下开始时刻和要删除的行号，后提交的一方发现对方已经在自己开始之后删除了同一行，于是放弃。 | P1 |
| L47 | 事务状态机与状态迁移检查 | — | I-TXN-04、I-TXN-05 `src/storage/new_txn/new_txn_impl.cpp:2015` | 检索为零 | 完全缺失 | 属于实现细节。 | 在 L46 的练习里用一个 `enum class` 表示三种状态即可。 | P3 |
| L48 | 最老的活跃事务时间戳，用它决定哪些旧版本可以清理 | — | I-TXN-16 `src/storage/new_txn/new_txn_manager_impl.cpp:413` | 检索为零 | 完全缺失 | `versions.cpp` 的旧版本永远留着，没有问「什么时候能删」。 | 在 `versions.cpp` 的讲解后加一道思考题。 | P3 |
| L49 | 元数据也有多个版本：键里带提交时间戳，取不晚于读取时刻的最新一条 | — | I-MVCC-09、I-MVCC-10 `src/storage/catalog/kv_utility_impl.cpp:49`；`src/storage/catalog/meta/db_meta_impl.cpp:186` | 检索为零 | 完全缺失 | 依赖 L51 的键值存储知识。 | 与 L51 合并说明。 | P3 |

## 六、缓冲、元数据与后台任务

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L50 | 借用计数（pin）：正在被使用的内存块不能被回收，用对象的构造与析构自动加减计数 | — | I-BUF-01、I-BUF-10、I-BUF-11、I-BUF-12 `src/storage/buffer/buffer_handle_impl.cpp:46`、`67` | `09-storage/README.md:40`–`52`；`09-storage/buffer/pin.cpp` | 完整覆盖 | 无 | 无 | — |
| L51 | 缓冲池：内存有上限，不够时淘汰最近最少使用的块（链表加哈希表），未落盘的块先写到临时文件 | — | I-PRE-29；I-BUF-02 到 I-BUF-09 `src/storage/buffer/buffer_manager_impl.cpp:77`、`259`、`352`；I-KV-14 | `09-storage/README.md:50` 末尾提到计数回到 0 才可以回收；检索「LRU」「最近最少使用」为零 | 部分覆盖 | 只有计数，没有「池」：没有容量上限、没有淘汰顺序、没有从磁盘重新加载。 | 新增 `09-storage/buffer/pool.cpp`：容量为 2 的缓冲池，用 `std::list` 加 `std::unordered_map` 记录使用顺序，装第 3 块时淘汰最久没用且计数为 0 的那一块。 | P1 |
| L52 | 文件读写由子类实现的虚函数完成（每种文件一个工作类） | — | I-BUF-13 `src/storage/buffer/file_worker/file_worker.cppm` | 虚函数由另一份矩阵负责；本领域没有对应例子 | 完全缺失 | 属于类设计在存储层的应用。 | 在 `source-guide/Infinity.md` 缓冲一节加一句指引。 | P3 |
| L53 | 键值存储与 LSM 树的基本概念；RocksDB 的用法：事务、快照、迭代器前缀扫描、合并算子 | — | I-PRE-28；I-KV-01 到 I-KV-06、I-KV-08 `src/storage/catalog/kv_store_impl.cpp:308`、`311`、`321`、`437` | `source-guide/Infinity.md:155` 一句；`07-build/cmake/projects.md:84` 讲了怎样找到这个包 | 仅有提及 | Infinity 的全部元数据都存在 RocksDB 里。学生不知道「有序的键值存储」能做前缀扫描，就读不懂目录层的任何一个函数。 | 新增 `09-storage/layout/kv.cpp`：用 `std::map<std::string, std::string>` 模拟，写入 `tbl/1/name`、`tbl/1/seg/0` 这样的键，再用 `lower_bound` 做前缀扫描。讲义说明 RocksDB 提供的就是这种接口加持久化。不要求安装 RocksDB。 | P1 |
| L54 | 元数据键的编码：前缀、库号、表号用分隔符拼成一个字符串键；删除先写一个标记键，由后台清理 | — | I-KV-09 到 I-KV-13 `src/storage/common/kv_code_impl.cpp:46`、`95`、`158`、`258` | 检索为零 | 完全缺失 | 依赖 L53。 | 并入 L53 的练习。 | P2 |
| L55 | 压缩（compaction）：把多个小段合并成大段，回收已删除行占的空间；触发条件 | H-DB-50 `src/index/hnsw/hnsw_impl.cpp:330`–`352`（图中已删除节点的清理） | I-BG-01、I-BG-02、I-BG-03 `src/storage/compaction/new_compaction_alg_impl.cpp` | `source-guide/Infinity.md:156` 一句 | 仅有提及 | 「只追加加标记删除」必然带来「空间什么时候回收」的问题，课程没有回答。 | 在 L19 的补充段落后加一个十几行的例子：把未删除的行复制到新数组，再替换旧数组。 | P2 |
| L56 | 后台线程的组织：周期触发线程（带超时的条件变量等待）、向队列投递空指针或终止任务让线程退出 | — | I-BG-04 到 I-BG-07 `src/storage/bg_task/periodic_trigger_thread_impl.cpp`；`src/storage/wal/bottom_executor_impl.cpp:65` | 第 8 章有阻塞队列与条件变量（并发本身由另一份矩阵负责）；`source-guide/Infinity.md:105`–`107` 提到工作循环 | 部分覆盖 | 「用一个特殊任务通知线程退出」和「带超时等待实现周期任务」两个惯用法没有单独的例子。 | 在第 8 章阻塞队列练习后加一个变体：投递 `std::nullopt` 表示结束。 | P2 |
| L57 | 复制与集群：主从角色、心跳、把日志同步给从节点 | — | I-PRE-36；I-CLU-01 到 I-CLU-09 `src/main/cluster_manager_leader_impl.cpp:69`、`87`、`444` | 检索为零 | 完全缺失 | 属于 Infinity 的分布式部分，第一遍阅读不需要。 | 在 `source-guide/Infinity.md` 标注集群相关目录第一遍不读。 | P3 |
