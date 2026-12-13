# J　第三方框架与测试工具：覆盖矩阵

结论：第 11 章让学生亲手跑通了 Protobuf、gRPC、Abseil 状态类型、GoogleTest、Google Benchmark 与 spdlog 各一个最小例子，入门路径成立；但两个工程里出现频率最高的写法（`TEST_F`、`TEST_P`、`ASSERT_*`、`absl::StrCat`、`oneof`、`fmt::format`、Thrift）在课程里要么只有一句话，要么完全没有，消毒器等质量工具也没有任何可运行的实验。

本文件共 67 行。状态计数（脚本从下表数出）：完整覆盖 14，基本覆盖 5，部分覆盖 8，仅有提及 10，完全缺失 30，存在错误 0，暂时无法验证 0。优先级计数：P0 0，P1 14，P2 21，P3 18。

读表说明：各列含义与 `H-编译链接与工程组织.md` 相同。「检索为零」表示在学习工程全部讲义和源码里用 `grep` 没有找到这个词。

## 一、Abseil

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J01 | `absl::Status` 与 `absl::StatusOr<T>`：`ok()`、`*result`、`status()`、`code()`、`message()`，以及 `NotFoundError` 这类构造函数 | H-DEP-01 `cmake/HectorDeps.cmake:7`；H-ERR 一节 | — | `11-frameworks/README.md:97`、`121`；`11-frameworks/rpc/status.cpp` | 基本覆盖 | 例子能运行，也讲清了「要么有值要么有错」。没有出现不带值的 `absl::Status` 与 `absl::OkStatus()`，也没有 `InvalidArgumentError`、`DataLossError` 等其他构造函数。 | 在 `status.cpp` 加一个返回 `absl::Status` 的 `remove(name)` 函数，成功时返回 `absl::OkStatus()`。 | P2 |
| J02 | 状态判断函数 `absl::IsNotFound`、`absl::IsDataLoss`，以及用 `ToString()` 打印状态 | H-DEP-01 | — | 检索 `IsNotFound`、`ToString` 为零 | 完全缺失 | Hector 的恢复代码靠 `IsDataLoss` 区分「文件损坏」与「其他错误」。 | 在 `status.cpp` 的 dog 分支把 `code() == kNotFound` 的比较换成 `absl::IsNotFound(result.status())`，并打印 `ToString()`。 | P2 |
| J03 | `absl::StrCat` 拼接错误信息，`absl::SimpleAtoi` 把文本转成整数 | H-DEP-02 `src/storage/file_wal_impl.cpp:96`（`src` 内 `StrCat` 共 102 次） | — | 检索 `StrCat`、`SimpleAtoi` 为零 | 完全缺失 | Hector 几乎每条错误信息都用 `StrCat`。学生第一次看到它不知道它与 `+` 拼接、`std::format` 有什么区别。 | 在 `status.cpp` 把错误信息改成 `absl::StrCat("no row named ", name)`，链接 `absl::strings`，讲义用两句话说明它接受任意个数、任意基本类型的参数。 | P1 |
| J04 | `absl::flat_hash_map` 与 `flat_hash_set`：接口与 `std::unordered_map` 基本相同，元素地址在扩容后失效 | H-DEP-03 `src/core/api.cppm:29`、`85`；`src/core/table.cppm:118` | I-CMK-28 `CMakeLists.txt:93`–`131`（Infinity 用的是 parallel-hashmap 与 abseil） | 检索 `flat_hash_map` 为零 | 完全缺失 | 学生会把它当成陌生容器。 | 在第 11 章第 4 节「读到陌生框架」加一条：它可以按 `unordered_map` 来读，区别只在内存布局和指针稳定性。不需要新练习。 | P2 |
| J05 | `absl::ComputeCrc32c` 与 `ExtendCrc32c` 的调用方式 | H-DEP-04 `src/storage/file_wal_impl.cpp:55`、`254` | — | 检索 `crc`、`Crc32c` 为零 | 完全缺失 | 校验和的概念与用法都没有（概念见 L 文件）。 | 与 L 文件的校验和练习合并：在第 9 章日志记录后追加 4 字节校验值，用 `absl::ComputeCrc32c` 计算。 | P2 |
| J06 | Abseil 命令行参数：`ABSL_FLAG`、`absl::GetFlag`、`absl::ParseCommandLine` | H-DEP-05 `src/server/main.cpp:30`–`31`、`50`、`105`–`106` | — | 检索 `ABSL_FLAG` 为零 | 完全缺失 | 这是读 Hector 服务端入口的第一个障碍。 | 在 `source-guide/Hector.md` 讲 `main.cpp` 的位置加三句话，解释宏定义了一个全局变量，`GetFlag` 读取它。 | P2 |
| J07 | Infinity 使用的命令行与配置库：CLI11 解析参数，tomlplusplus 读配置文件 | — | I-MAIN 一节；I-CMK-28；清单 1.4 节 `src/CMakeLists.txt:297`–`313` | `source-guide/Infinity.md:92`–`93` 一句 | 仅有提及 | 只说了库名。 | 可选。在源码导读里补一句「配置项先找 `config.cppm` 的成员，再回到 TOML 文件」。 | P3 |

## 二、Protocol Buffers

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J08 | `.proto` 文件的基本语法：`syntax = "proto3"`、`package`、`message`、字段编号、`repeated`、`service` 与 `rpc` | H-DEP-06；H-PRE-27 `proto/hector/v1/hector.proto` | — | `11-frameworks/README.md:70`–`81`；`11-frameworks/rpc/lookup.proto` | 完整覆盖 | 无 | 无 | — |
| J09 | 字段编号一旦发布就不能改，以及 proto3 的默认值语义（没有设置的整数读出来是 0，无法区分「没填」与「填了 0」） | H-PRE-27 | — | `11-frameworks/README.md:70`–`81` 讲了编号的作用；检索「默认值」在本章为零 | 部分覆盖 | 默认值语义没有讲，而 Hector 用 `optional` 和 `has_seed()` 正是为了解决它。 | 在 `message.cpp` 里新建一个空的请求并打印 `row_id()`，让学生看到 0，再引出 J10。 | P2 |
| J10 | `optional` 字段与 `has_x()`，`oneof` 与 `kind_case()`，`map<K, V>` 字段 | H-DEP-06 `src/server/proto_convert.cpp`（`has_seed()`、`kind_case()`、`Map`） | — | `source-guide/Hector.md:151` 一句（`oneof` 表示几种选择中至多设置一种）；检索 `kind_case`、Protobuf 的 `has_x()` 为零 | 仅有提及 | 课程只解释了 `oneof` 这个词，没有例子。Hector 的字段值就是一个 `oneof`，请求转换代码的主体是对 `kind_case()` 做 `switch`。没有这一条读不懂 `proto_convert.cpp`。 | 在 `lookup.proto` 加一个 `message Value { oneof kind { int64 number = 1; string text = 2; } }`，在 `message.cpp` 里 `switch (value.kind_case())`。 | P1 |
| J11 | 生成类的读写接口：`x()`、`set_x()`、`add_x()`、`x_size()` | H-DEP-06 | — | `11-frameworks/README.md:101`–`117`；`11-frameworks/rpc/message.cpp` | 完整覆盖 | 无 | 无 | — |
| J12 | 嵌套消息的 `mutable_x()`，`RepeatedPtrField` 与 `RepeatedField` 的遍历、`Reserve`、`Add` | H-DEP-06 `src/server/proto_convert.cpp` | — | 检索 `mutable_`、`RepeatedPtrField` 为零 | 完全缺失 | 课程的消息只有标量和 `repeated float`，没有嵌套消息，因此没有机会出现 `mutable_x()`。 | 与 J10 合并：给请求加一个 `Value filter = 3;`，用 `request.mutable_filter()->set_number(7)` 填写。 | P1 |
| J13 | 序列化与反序列化：`SerializeAsString`、`ParseFromString`，字节串用 `std::string` 保存 | H-DEP-06；H-TST-16 `tests/build/proto_smoke_test.cpp` | — | `11-frameworks/README.md:123`；`11-frameworks/rpc/message.cpp` | 完整覆盖 | 无 | 无 | — |
| J14 | 变长整数编码（varint）与线上格式的大致样子 | H-PRE-27 | — | 检索 `varint`、「变长整数」为零 | 完全缺失 | 属于背景知识，不影响读 Hector 源码。 | 可选。在 `message.cpp` 打印 `bytes.size()`，让学生看到 7 只占 2 个字节即可。 | P3 |
| J15 | 生成代码的文件名规律（`x.pb.h`、`x.grpc.pb.h`）与「不要手工修改、不用逐行阅读」 | H 清单 18.1、18.2 节；H-CMK-48 | I-GEN-06 `tools/generate_rpc_code.py:41`–`52` | `11-frameworks/README.md:101`–`117` | 完整覆盖 | 无 | 无 | — |
| J16 | 边界转换层：把 Protobuf 消息转换成工程内部的结构体，核心层不依赖生成代码 | H-DB 14.1 节 `src/server/proto_convert.cpp` | I-NET 一节 `src/network/infinity_thrift_service_impl.cpp:327` | `11-frameworks/README.md:127`–`164` 的调用里直接使用生成类型 | 部分覆盖 | 课程的服务实现直接读请求对象，没有「转换成内部类型再调用核心」这一层。 | 在 `service.cpp` 里先把请求转换成一个内部结构体 `Query{int row; std::vector<float> point;}`，再调用普通函数。 | P1 |

## 三、gRPC 与 Thrift

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J17 | 服务端：继承生成的 `Service` 类并重写方法，返回 `grpc::Status` | H-DEP-07 `src/server/hector_service.cpp` | — | `11-frameworks/README.md:127`–`140`；`11-frameworks/rpc/service.h`、`service.cpp` | 完整覆盖 | 无 | 无 | — |
| J18 | `grpc::ServerBuilder`：`RegisterService`、`BuildAndStart`，以及 `Shutdown` | H-DEP-07 | — | `11-frameworks/README.md:127`–`140`；`11-frameworks/rpc/call.cpp` | 完整覆盖 | 无 | 无 | — |
| J19 | 监听真实端口：`AddListeningPort("地址:端口", grpc::InsecureServerCredentials(), &实际端口)`，以及端口被占用时的表现 | H-DEP-07；H-TST-15 `tests/server/hectord_cli_test.cpp:193`、`221` | — | 检索 `AddListeningPort` 为零 | 完全缺失 | 课程只用进程内通道。学生没有启动过一个能被另一个进程访问的服务。 | 新增 `11-frameworks/rpc/listen.cpp`：监听 `127.0.0.1:0`，打印系统分配的端口，再用 `grpc::CreateChannel` 连接自己并调用一次。 | P1 |
| J20 | 客户端：通道、`NewStub`、`grpc::ClientContext`、同步调用并检查返回的状态 | H-DEP-07；H-TST-14 `tests/server/service_integration_test.cpp:155`–`194` | — | `11-frameworks/README.md:127`–`140`；`11-frameworks/rpc/call.cpp` | 完整覆盖 | 无 | 无 | — |
| J21 | 进程内通道 `InProcessChannel`，用来做不经过网络的集成测试 | H-TST-14 `tests/server/service_integration_test.cpp:155`–`194` | — | `11-frameworks/README.md:138`；`11-frameworks/rpc/call.cpp` | 完整覆盖 | 无 | 无 | — |
| J22 | gRPC 状态码 `grpc::StatusCode`，以及把 `absl::Status` 转换成 `grpc::Status` | H-DEP-07；H-PRE-28；H-ERR 一节 | — | `11-frameworks/README.md:119`–`125` 区分了三种「失败」；检索 `StatusCode` 为零 | 部分覆盖 | 讲了概念上的区别，没有转换代码。课程的服务方法只返回 `grpc::Status::OK`。 | 让 `service.cpp` 在查不到时返回 `grpc::Status(grpc::StatusCode::NOT_FOUND, ...)`，客户端打印 `error_code()` 与 `error_message()`。 | P1 |
| J23 | 消息大小上限 `SetMaxReceiveMessageSize` 与 `RESOURCE_EXHAUSTED` | H-DEP-07；H-TST-14 `tests/server/service_integration_test.cpp:637`–`640` | — | 检索为零 | 完全缺失 | 属于服务配置细节。 | 在 J19 的练习后加一句说明即可。 | P3 |
| J24 | 一元调用模型（一次请求对应一次响应）与截止时间 | H-PRE-28 | — | `11-frameworks/README.md:127`–`164` 实际做的就是一元调用，没有给出这个名称；检索「截止」为零 | 部分覆盖 | 没有说明还存在流式调用，也没有截止时间。 | 在第 2 节第五步加两句话，点出名称并说明 Hector 的 14 个接口全部是一元调用。 | P3 |
| J25 | Thrift 接口定义文件与代码生成：一份 `.thrift` 生成 C++ 服务端与 Python 客户端代码 | — | I-GEN-06 `thrift/infinity.thrift`；`tools/generate_rpc_code.py:41`–`52`；I-PRE-21 | `source-guide/Infinity.md:135` 一句 | 仅有提及 | Infinity 的主要入口是 Thrift，课程没有展示过任何 `.thrift` 语法。 | 在 `source-guide/Infinity.md` 加一张 Protobuf 与 Thrift 的对照表（`message` 对 `struct`、字段编号写法、`service`），并贴 `infinity.thrift` 里 `InsertRequest` 的原文。 | P1 |
| J26 | Thrift 生成代码的使用方式：继承 `InfinityServiceIf`，结果通过第一个引用参数带回 | — | I-GEN-07 `src/network/thrift_server_impl.cpp:46`–`50`、`107`–`108`；`src/network/infinity_thrift_service_impl.cpp:327` | 检索 `ServiceIf` 为零 | 完全缺失 | 与 gRPC 「返回状态、响应走指针参数」的约定不同。 | 并入 J25 的对照表，加一行「方法签名」。 | P2 |

## 四、日志、格式化与其他库

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J27 | spdlog 的基本用法：`spdlog::info` 与 `{}` 占位符 | H-DEP-08 `src/storage/file_wal_impl.cpp:402`、`578`；`src/server/main.cpp:110` | I-CMK-28；I-MAIN 一节（日志初始化） | `11-frameworks/README.md:237`–`239`；`11-frameworks/quality/log.cpp` | 完整覆盖 | 无 | 无 | — |
| J28 | 日志级别（`warn`、`error`）与按级别过滤，默认日志器 `set_default_logger`，输出目标（sink）如 `stderr_color_mt`、轮换文件 | H-DEP-08 `src/server/hector_service.cpp:26`；`src/server/main.cpp:110` | I-MAIN 一节 | `source-guide/Infinity.md:92`–`93` 一句提到日志轮换；检索 `warn`、`sink` 在第 11 章为零 | 仅有提及 | 课程只打印了一条信息级日志，学生不知道日志有级别，也不知道日志写到哪里可以配置。 | 在 `log.cpp` 加一条 `spdlog::warn` 与一行 `spdlog::set_level(spdlog::level::warn)`，观察信息级日志消失。 | P2 |
| J29 | 测试里捕获日志：`ostream_sink_mt` 写进字符串流再断言内容 | H-DEP-08（测试里的 `ostream_sink_mt`） | — | 检索为零 | 完全缺失 | 属于测试技巧。 | 可选，不必补。 | P3 |
| J30 | `fmt::format` 与 `std::format` 的格式串语法（`{}`、`{:.3f}`、`{:>8}`） | H-STL 一节（`std::format`，由另一份矩阵负责语法） | I-CMK-28 `CMakeLists.txt:93`–`131`（fmt 库）；I-ERR 一节（错误信息用 `fmt::format` 拼接） | 检索 `fmt::`、`std::format` 为零；`log.cpp` 只用了最简单的 `{}` | 部分覆盖 | Infinity 的错误信息和日志几乎全部经过 `fmt::format`。课程只在 spdlog 里出现过 `{}`，没有单独调用过格式化函数，也没有格式说明符。 | 在 `11-frameworks/quality/log.cpp` 加一行 `std::string line = fmt::format("{:>6} {:.3f}", 7, 0.25f);`（spdlog 自带 fmt），并打印。 | P1 |
| J31 | Infinity 的其他第三方库各自做什么：Arrow 与 Parquet（导入导出）、simdjson 与 nlohmann-json、roaring（压缩位图）、re2 与 pcre2（正则）、lz4 与 zstd（压缩）、jemalloc（内存分配器）、libevent、oatpp（HTTP） | — | 清单 1.4 节 `vcpkg.json:8`–`47`；I-CMK-28 `CMakeLists.txt:93`–`131` | `source-guide/Infinity.md:90` 只提到 vcpkg 与 RocksDB | 仅有提及 | 学生看到 `target_link_libraries` 里三十多个名字时无从判断哪些值得了解。 | 在 `source-guide/Infinity.md` 构建一节加一张三列小表：库名、一句话用途、第一遍是否需要了解。 | P2 |
| J32 | 第三方代码的三种引入方式：包管理器加 `find_package`、仓库内源码加 `add_subdirectory`、纯头文件只加包含路径 | H-DEP 一节末尾（只有 Homebrew 与 FetchContent 两种） | 清单 1.4 节 `third_party/CMakeLists.txt:4`–`30`；`src/CMakeLists.txt:297`–`313` | `11-frameworks/README.md:181`；`11-frameworks/quality/CMakeLists.txt:3`–`6`；`07-build/cmake/packages.md` | 基本覆盖 | 课程实际演示了 `find_package` 与 `add_subdirectory` 两种，并说明了 Hector 用 FetchContent、Infinity 用 vcpkg。纯头文件库这一种没有点出。 | 在 `packages.md` 末尾加一句：有些库只有头文件，清单里只会出现 `target_include_directories`。 | P3 |
| J33 | 第 11 章质量练习的依赖从哪里来 | H-DEP-08、H-DEP-09、H-DEP-10 `cmake/HectorDeps.cmake:28`、`40`、`48` | — | `11-frameworks/README.md:170`–`181`；`11-frameworks/quality/CMakeLists.txt:1`–`6` | 部分覆盖 | 练习读取 `../Hector/build/release/_deps`，要求学生事先把 Hector 完整构建过一次。讲义写了检查命令，但没有写目录不存在时怎样得到它，只说「先用上面的标准库练习」。没有构建过 Hector 的学生做不了本节。 | 在检查命令前加一步「先在 Hector 目录执行 `cmake --preset release` 与 `cmake --build --preset release`，这一步会联网下载三个库」；或者改用 `FetchContent` 自己取得依赖（见 I 文件 FetchContent 一行）。 | P1 |

## 五、GoogleTest 与 GoogleMock

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J34 | `TEST(组名, 用例名)` 与 `EXPECT_EQ`，链接 `GTest::gtest_main` 得到入口 | H-TST-01 `tests/distance/metric_test.cpp:18`–`21`；H-DEP-09 | I-TST-02（`TEST` 14 处） | `11-frameworks/README.md:183`–`196`；`11-frameworks/quality/unit.cpp` | 完整覆盖 | 无 | 无 | — |
| J35 | 读失败报告：从用例名、文件行号、期望值与实际值定位问题 | H-TST-01 | I-TST-02 | `11-frameworks/README.md:198`–`216` | 完整覆盖 | 无 | 无 | — |
| J36 | `--gtest_filter` 只运行部分用例（含用减号排除） | H-CMK-47 | I-TST-08 `.github/workflows/tests.yml:280`（`--gtest_filter=-*SLOW_*`） | `11-frameworks/README.md:193` | 基本覆盖 | 讲了按完整名字选择一个用例。没有通配符 `*`，也没有减号排除。 | 在同一处加两条命令：`--gtest_filter='Distance.*'` 与 `--gtest_filter='-*Reverse*'`。 | P2 |
| J37 | `EXPECT_*` 与 `ASSERT_*` 的区别：前者失败后继续，后者立即结束当前用例 | H-TST-01（`ASSERT_TRUE` 360 次） | I-TST-02 | `source-guide/Hector.md:161` 一句；检索 `ASSERT_` 在课程源码中为零 | 仅有提及 | Hector 的典型写法是先 `ASSERT_TRUE(result.ok())` 再 `EXPECT_EQ(*result, ...)`。不懂区别就看不出为什么第一句必须用 `ASSERT`。 | 在 `unit.cpp` 新增一个用例：对 `std::optional<int>` 先 `ASSERT_TRUE(value.has_value())` 再 `EXPECT_EQ(*value, 7)`，讲义说明如果第一句换成 `EXPECT` 会解引用空值。 | P1 |
| J38 | 测试夹具：`class XTest : public ::testing::Test`、`SetUp()`、`TearDown()`、`TEST_F` | H-TST-02 `tests/core/engine_test.cpp:72`–`95` | I-TST-02（`TEST_F` 725 处）；I-TST-03 `src/unit_test/base_test.cppm:29`–`30`、`57`–`81`；I-PRE-37 | `source-guide/Hector.md:161` 表格里出现一次名字；检索 `SetUp` 为零 | 仅有提及 | 这是两个工程里数量最多的测试形式，课程没有任何例子。 | 在 `11-frameworks/quality/` 新增 `fixture.cpp`：夹具在 `SetUp()` 里准备一个含三行的 `std::vector`，两个 `TEST_F` 分别修改与读取，证明每个用例拿到的是新对象。 | P1 |
| J39 | 参数化测试：`TestWithParam<T>`、`TEST_P`、`GetParam()`、`INSTANTIATE_TEST_SUITE_P`、`::testing::Values` 与 `ValuesIn` | H-TST-03 `tests/core/schema_test.cpp:114`–`150` | I-TST-02（`TEST_P` 322 处）；I-TST-04 `src/unit_test/planner/explain_basic_ut.cpp:72` | 检索 `TEST_P`、`INSTANTIATE` 为零 | 完全缺失 | Infinity 用它让同一组用例在不同配置文件下各跑一遍，用例名带有 `/0`、`/1` 后缀，学生在测试输出里会直接遇到。 | 在 J38 的文件里加一个参数化用例：三组 `(a, b, 期望距离)`，运行后观察 `ctest -N` 里带后缀的名字。 | P1 |
| J40 | 浮点比较断言 `EXPECT_FLOAT_EQ` 与 `EXPECT_NEAR(值, 参考值, 误差上界)` | H-TST-05 `tests/distance/metric_test.cpp:21`；`tests/distance/distance_kernel_test.cpp:90`、`99` | I-TST 一节（距离与量化的单元测试） | 检索 `EXPECT_NEAR`、`EXPECT_FLOAT_EQ` 为零 | 完全缺失 | 第 10 章的 NEON 版本和标量版本结果可能相差最后几位，用 `EXPECT_EQ` 比较会失败。课程没有告诉学生这种情况下该用什么断言。 | 在 `unit.cpp` 加一个用例比较 `0.1f + 0.2f` 与 `0.3f`：先用 `EXPECT_EQ` 看失败，再换成 `EXPECT_FLOAT_EQ`，最后用 `EXPECT_NEAR` 并解释误差上界怎样选。 | P1 |
| J41 | GoogleMock 匹配器：`EXPECT_THAT(值, ElementsAre(...))`、`HasSubstr(...)` | H-TST-04 `tests/core/engine_test.cpp:32`–`33`、`100`、`243` | — | 检索 `EXPECT_THAT`、`gmock` 为零 | 完全缺失 | Hector 断言容器内容和错误信息时都用它。 | 在 J38 的文件里加一句 `EXPECT_THAT(rows, ::testing::ElementsAre(1, 2, 3));`，链接 `GTest::gmock`。 | P2 |
| J42 | `SCOPED_TRACE`：给循环里的失败标注当前循环变量 | H-TST-06 `tests/distance/distance_kernel_test.cpp:69`–`77` | — | 检索为零 | 完全缺失 | 属于读测试时的辅助知识。 | 在 J40 的练习后加一句说明即可。 | P3 |
| J43 | 手写替身（fake）代替真实依赖，记录事件序列并注入失败 | H-TST-07 `tests/core/fake_wal.h:27`–`199`；H-TST-08 `tests/core/engine_test.cpp:155`、`216` | — | `source-guide/Hector.md:162` 一句 | 仅有提及 | 这是 Hector 验证「先写日志、再同步、最后改内存」顺序的方法。课程第 9 章的日志练习没有对应的测试。 | 在第 9 章日志练习旁加一个 `FakeLog`，它把每次调用的名字追加到 `std::vector<std::string>`，测试断言顺序为 `append`、`sync`、`apply`。 | P2 |
| J44 | 死亡测试 `ASSERT_EXIT` 与 `std::_Exit`：在子进程里模拟崩溃，再由父进程验证恢复 | H-TST-09 `tests/core/engine_replay_test.cpp:247`–`256` | — | 检索 `ASSERT_EXIT`、`_Exit` 为零 | 完全缺失 | 课程讲义自述无法验证断电场景（`09-storage/README.md:174`），而这正是 Hector 的验证办法。 | 在第 9 章日志文件练习后加一个可选实验：写入后调用 `std::_Exit(0)`，再启动一次程序读回。 | P2 |
| J45 | 测试辅助：`::testing::TempDir()`、当前用例名、每个用例独立目录 | H-TST-10 `tests/core/engine_replay_test.cpp:110`–`111` | I-TST-03 `src/unit_test/base_test.cppm:104`–`110`（固定目录 `/var/infinity`） | 检索 `TempDir` 为零 | 完全缺失 | Infinity 的单元测试要求 `/var/infinity` 可读写，这一点课程没有提醒。 | 在 `source-guide/Infinity.md` 测试一节加一句环境要求。 | P3 |
| J46 | 自己写测试入口：`::testing::InitGoogleTest(&argc, argv); return RUN_ALL_TESTS();` | — | I-TST-01 `src/unit_test/main.cpp:17`–`20` | 检索 `InitGoogleTest` 为零；课程用 `gtest_main` | 完全缺失 | 只需认得。 | 在第 11 章讲 `gtest_main` 的位置加一句「不链接它时要自己写这两行」。 | P3 |
| J47 | 故障注入与损坏测试：截断文件、改坏魔数、让写入返回错误；逐字节断言二进制布局 | H-TST-11 `tests/storage/file_wal_test.cpp:262`、`278`、`328`；H-TST-12 `tests/storage/byte_io_test.cpp:49`–`52` | — | 检索为零；第 9 章的编解码练习靠打印验证 | 完全缺失 | 第 9 章的小端编码练习没有任何自动断言。 | 给第 9 章的编码函数加一个 GoogleTest 用例，断言 `0x01020304` 编码后等于 `"\x04\x03\x02\x01"`。 | P2 |
| J48 | 编译期测试：用 `static_assert` 锁定签名与常量 | H-TST-16 `tests/build/proto_smoke_test.cpp:21`–`33` | — | `static_assert` 的语法由另一份矩阵负责；本章检索为零 | 完全缺失 | 作为测试手段没有出现。 | 可选。 | P3 |
| J49 | 以精确算法为基准验证近似算法（召回率阈值、结果完全一致） | H-TST-13 `tests/index/hnsw_index_test.cpp:197`–`199`；`tests/index/inverted_index_test.cpp:98` | I-TST-12（基准程序计算召回率） | `10-search/` 的召回率练习（打印召回率，没有断言） | 部分覆盖 | 第 10 章算出了召回率，但它没有成为一条会失败的测试。 | 把召回率练习登记成 CTest 测试，用 `PASS_REGULAR_EXPRESSION` 或退出码要求召回率不低于某个值。 | P2 |
| J50 | 测试文件写成模块实现单元，GoogleTest 的宏靠全局模块片段引入 | H-MOD-09 `tests/core/column_store_test.cpp:1`、`13`–`15` | I-TST-05 `src/unit_test/storage/wal/wal_entry_ut.cpp:15`–`21`；I-TST-06 `src/unit_test/gtest_expand.h:35`–`40` | 检索为零 | 完全缺失 | 见 I 文件模块一节的对应行，这里只记测试侧。 | 与 I109 合并处理。 | P2 |

## 六、基准与评测

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J51 | 微基准的写法：`benchmark::State`、`for (auto _ : state)`、`DoNotOptimize`、`BENCHMARK`、`benchmark_main` | H-TST-18 `bench/distance_kernel_bench.cpp:24`–`39`；H-DEP-10 | — | `11-frameworks/README.md:218`–`235`；`11-frameworks/quality/bench.cpp` | 完整覆盖 | 无 | 无 | — |
| J52 | 带参数的基准：`state.range(n)`、`->Arg`、`->ArgsProduct`、`->ArgNames`、`SetItemsProcessed` | H-TST-18 `bench/flat_index_bench.cpp:50`–`68`；H-DEP-10 | — | 检索 `state.range`、`ArgsProduct` 为零 | 完全缺失 | Hector 的基准全部按维度和行数展开，输出里的 `dim:768` 这类后缀课程没有解释。 | 在 `bench.cpp` 加一个对长度为 `state.range(0)` 的向量求平方和的基准，登记 `->Arg(64)->Arg(1024)`。 | P2 |
| J53 | 读基准结果：`Time`、`CPU`、`Iterations` 三列的含义 | H-TST-19 `bench/results/c1-simd-distance.md:33` | — | `11-frameworks/README.md:227`–`235` | 完整覆盖 | 无 | 无 | — |
| J54 | 基准方法：必须用 Release 构建、重复多次取中位数、变异系数、带消毒器的数字无效 | H-TST-19 `bench/results/c1-simd-distance.md:89`–`95`；H-PRE-33 | I-TST-12 | `11-frameworks/README.md:175`（用了 Release）、`:235`（保持条件一致、比较多轮读数） | 部分覆盖 | 命令里用了 Release 但没有解释为什么，也没有 `--benchmark_repetitions` 与中位数。 | 在该节末尾加一条命令 `--benchmark_repetitions=5 --benchmark_report_aggregates_only=true`，并让学生用 Debug 构建再跑一次对比。 | P2 |
| J55 | 用 `std::chrono::steady_clock` 手工计时，以及它的局限 | H-TST-21 `bench/hector_eval.cpp` | I-TST-12（基准程序里的计时器） | `11-frameworks/README.md:168`；`11-frameworks/timing/clock.cpp` | 完整覆盖 | 无 | 无 | — |
| J56 | 离线评测指标：每秒查询数、P50 与 P99 延迟、建索引时间、内存占用 | H-TST-21 `bench/hector_eval.cpp:216`、`240`、`283`–`286`、`303`、`402` | I-TST-12 `benchmark/local_infinity/CMakeLists.txt:2`、`59`、`115` | 检索 `P99`、`QPS` 为零 | 完全缺失 | 学生读不懂两个工程的评测报告。 | 在第 10 章召回率练习后加一个小练习：记录 100 次查询各自的耗时，排序后取第 50 个和第 99 个。 | P2 |
| J57 | 向量数据集文件格式 fvecs 与 ivecs | H-TST-22 `bench/eval_io_impl.cpp:20`–`41` | I-TST-12（基准程序读取 SIFT 数据集） | 检索为零 | 完全缺失 | 只在跑真实数据集时需要。 | 可选。在第 9 章小端解码练习后加一道题：按「4 字节维度加若干 4 字节浮点数」解出一条记录。 | P3 |
| J58 | 检索质量评测 nDCG@10 与标准数据集 | H-TST-24 `bench/hybrid/evaluate.py:84`–`89` | — | 检索为零 | 完全缺失 | 属于 Python 侧的评测。 | 第一遍可跳过。 | P3 |
| J59 | 基准冒烟测试：用极短时间运行基准并检查输出 | H-TST-20 `bench/CMakeLists.txt:6`–`47`；`bench/bench_smoke.cmake` | — | `11-frameworks/quality/CMakeLists.txt:14`（`--benchmark_min_time=0.01s` 登记成测试） | 基本覆盖 | 课程做了同样的事，但讲义没有点明「这样做是为了保证基准程序不会悄悄坏掉」。 | 在第 11 章第 3 节加一句说明并指向 Hector 的 `bench_smoke.cmake`。 | P3 |

## 七、质量工具与其他测试层

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J60 | 消毒器（sanitizer，编译时插入检查代码，运行时报告内存错误或数据竞争）：地址、未定义行为、线程三种，以及报告的读法 | H-PRE-31；H-CMK 一节（`asan`、`tsan` 预设）；H-CMK-46 | I-CMK-18 `CMakeLists.txt:225`–`227`、`253`–`284`；I-PRE-38 | `source-guide/Hector.md:165` 一句；检索 `fsanitize` 为零 | 仅有提及 | 课程没有任何一次运行。第 3 章的悬空引用、第 8 章的数据竞争都是最适合用它演示的例子，却只靠文字描述。 | 在 `07-build/` 新增一个只有十行的越界读取程序和一条 `target_compile_options(... -fsanitize=address)` 加同名链接选项，讲义逐段解释报告里的错误类型、出错位置与分配位置。第 8 章的竞争例子同样用 `-fsanitize=thread` 跑一次。 | P1 |
| J61 | 消毒器的运行时选项（`ASAN_OPTIONS`、`TSAN_OPTIONS`）与两种消毒器不能同时开 | H-PRE-31；H-TST-17 `tests/build/CMakeLists.txt:41`–`96` | I-CMK-18 | 检索为零 | 完全缺失 | 属于进阶配置。 | 在 J60 的练习后加一句说明。 | P3 |
| J62 | 代码格式化 clang-format 与静态检查 clang-tidy | H-TST-17 `tests/build/fixtures/bad_format.cc`；H-CMK 一节 | I-CMK-38 `.clang-format:1`–`17`；`lefthook.yml:93`–`109` | `source-guide/Hector.md:165` 一句 | 仅有提及 | 学生不知道仓库根目录的 `.clang-format` 是做什么的，也没有运行过格式化。 | 在 `01-clion/` 加一小节：CLion 会读取 `.clang-format`，按 ⌥⌘L 格式化；命令行等价写法是 `clang-format -i 文件`。 | P2 |
| J63 | 覆盖率插桩与报告 | — | I-CMK-19 `CMakeLists.txt:244`–`246`；I-TST-13 `.github/workflows/tests.yml:290`–`291` | 检索「覆盖率」在课程讲义中为零 | 完全缺失 | 只在 Infinity 的持续集成里用到。 | 第一遍可跳过。 | P3 |
| J64 | 持续集成流程与构建镜像（GitHub Actions、Docker） | — | I-CMK-40 `.github/workflows/tests.yml:136`–`204`；I-CMK-37；I-PRE-39 | 检索 `Docker` 为零 | 完全缺失 | Infinity 官方推荐在构建镜像里编译，macOS 本机构建不是主路径。课程应当明说这一点。 | 在 `source-guide/Infinity.md` 构建一节加一句「官方构建环境是 Ubuntu 镜像，本课程只读源码，不要求本机构建」。 | P2 |
| J65 | sqllogictest：`.slt` 文件格式（`statement ok`、`query I`、`----` 之后是期望输出） | — | I-TST-09 `test/sql/dql/result_cache/cached_knn_scan.slt:1`–`30`；I-TST-10 `tools/sqllogictest.py:86` | `source-guide/Infinity.md:19`、`163`–`166` | 基本覆盖 | 源码导读把 `.slt` 当作阅读入口，并说明了怎样对照语句和期望结果。没有说明这些文件由外部程序通过 PostgreSQL 协议执行。 | 在同一处加一句执行方式。 | P3 |
| J66 | Python 端测试（pytest 夹具启动真实服务）与 Python 客户端 | H-TST-23 `clients/python/tests/conftest.py:40`–`80`；H-DEP-13 | I-TST-11 `python/test_pysdk/conftest.py:39`–`71`；I-PRE-40 | 检索 `pytest` 为零 | 完全缺失 | 不属于 C++ 课程的主线。 | 在两份源码导读里各加一句「Python 目录是客户端和集成测试，第一遍不读」。 | P3 |
| J67 | 启动真实可执行文件的命令行测试（`posix_spawn`、管道、`waitpid`、退出码） | H-TST-15 `tests/server/hectord_cli_test.cpp:41`–`160`；H-PRE-15 | — | 检索 `posix_spawn`、`waitpid` 为零 | 完全缺失 | 属于系统编程，只在一个测试文件里用到。 | 第一遍可跳过。 | P3 |
