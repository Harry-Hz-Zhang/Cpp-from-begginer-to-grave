# Infinity 知识点清单（从源码独立提取）

本文档回答一个问题：一个人要读懂并参与开发 Infinity（infiniflow/infinity，面向大模型应用的数据库，支持稠密向量、稀疏向量、张量和全文的混合检索），需要掌握哪些知识。全部内容只从 Infinity 源码提取，没有参考任何学习项目。

## 0. 来源与范围记录

### 0.1 选取的提交

| 项目 | 内容 |
|---|---|
| 分支 | `origin/main` |
| 完整提交号 | `d24c9383364690d5aae4534c452b3a8983c853a3` |
| 提交时间 | 2026-12-12 08:32:42 +0800 |
| 提交标题 | `feat(rust): add PostgreSQL protocol compatibility for DBX (#3660)` |
| 选择依据 | 任务方已经用 `git fetch` 与 `git ls-remote` 核实，它是 13 个远程分支里提交时间最新的一个；第二新的是 `origin/0.7-test`（2026-02-28）。我在本地仓库用 `git log -1 --format='%H %ci %s' d24c938` 复核了提交号、时间和标题，三者一致。 |
| 阅读对象 | 该提交导出的只读快照 `/tmp/cpp-review-refs/infinity/`。本文所有路径都相对这个快照的根目录。 |
| 项目版本 | `0.7.5`（`CMakeLists.txt:33`，`vcpkg.json:3`） |

### 0.2 本地旧 main 与最新提交的差异分析

本地仓库的 `main` 停在 `22c627e`（2026-11-20，标题 `add license header (#3577)`）。我只执行了只读命令 `git diff --stat 22c627e d24c938`、`git diff --name-status`、`git ls-tree` 和 `git log`，没有切换分支，也没有修改任何文件。结论如下。

1. 两个提交之间一共有 55 次提交，改动 576 个文件，新增 134968 行，删除 39832 行。按文件状态统计，新增 125 个，删除 19 个，修改 432 个。
2. 差异的主体是 Rust 代码而不是 C++ 代码。按扩展名统计，改动的文件里有 291 个 `.rs`、90 个 `.py`、38 个 `.toml`、29 个 `.go`，而 C++ 相关只有 20 个 `.cpp`、6 个 `.cppm`、5 个 `.h`。
3. Rust 引擎不是这段时间新出现的领域。`rust_engine/` 目录在旧提交 `22c627e` 里已经存在（415 个文件），最新提交里是 475 个文件，其中 394 个 `.rs`，共约 33.9 万行。因此「仓库里有一套 Rust 重写版」这个事实对两个提交都成立，最新提交只是让它继续长大，并新增了 PostgreSQL 线协议兼容。
4. `src/` 下的 C++ 改动只涉及 29 个文件，新增 2585 行，删除 294 行。改动集中在 RAG 分词器（`src/common/analyzer/rag_analyzer_impl.cpp`，以及新增的 `unicode_nfc.h` 和 `unicode_nfc_data.h` 两个文件，用来做 Unicode 的 NFC 规范化）、全文高亮、短语迭代器、IVF 内存索引、二级索引内存结构、`new_txn_index_impl.cpp`（内存索引转储的冲突处理）和对应的单元测试。
5. 目录没有重组。两个提交的顶层目录列表一致，最新提交只多了 `AI_POLICY.md`、`tasks/`、`scripts/ymake.sh`、`scripts/install.sh`、`tools/loadtest/`、`tools/pg_compat/`、`go/cmd/*_benchmark/` 等文件或目录。
6. 构建系统没有变化。`git diff --stat 22c627e d24c938 -- CMakeLists.txt src/CMakeLists.txt vcpkg.json cmake` 的输出为空。
7. 对知识点清单的影响有两条。第一，C++ 部分唯一新增的小领域是 Unicode 规范化表。第二，读者需要知道仓库里同时存在 C++ 引擎（`src/`，被 `AGENTS.md:10-12` 称为行为基准）和 Rust 移植版（`rust_engine/`，磁盘格式相同），两者通过 `python/restart_test/test_cross_engine_*` 做交叉校验。本文只提取 C++ 引擎的知识点，Rust 部分只记录存在性和规模。

### 0.3 已通读、抽样和未检查的范围

「通读」指从头到尾逐行读过；「抽样」指只读了指定的行段，或者只做了 `grep` 定位。

| 范围 | 状态 | 说明 |
|---|---|---|
| `CMakeLists.txt`、`src/CMakeLists.txt`、`src/parser/CMakeLists.txt`、`third_party/CMakeLists.txt`、`cmake/Packaging.cmake`、`client/cpp/CMakeLists.txt`、`benchmark/CMakeLists.txt`、`benchmark/common/CMakeLists.txt`、`benchmark/remote_infinity/CMakeLists.txt` | 通读 | 自写 CMake 的全部内容，共 9 个文件。 |
| `benchmark/local_infinity/CMakeLists.txt`（410 行） | 抽样 | 只确认它定义了 7 个可执行目标，链接清单与 `remote_infinity` 相同。 |
| `cmake/toolchains/` 5 个文件、`cmake/triplets/` 5 个文件 | 抽样 | 通读了 `x86_64-linux-v3`、`arm64-linux` 两组，其余 3 组只是 `-march` 级别不同。 |
| `vcpkg.json`、`.clang-format`、`lefthook.yml`、`.gitmodules`、`.github/workflows/x64-x64-libstdc++.modules.json`、`src/parser/generate_parser.sh` | 通读 | 仓库里没有 `CMakePresets.json`，也没有 `.clang-tidy`。 |
| `AGENTS.md` 第 1 到 150 行、`scripts/Dockerfile_infinity_builder_ubuntu22` 第 1 到 120 行、`.github/workflows/tests.yml` 第 1 到 400 行里的构建与测试命令 | 抽样 | `release.yml`、`slow_tests.yml`、`rust_engine.yml`、`pr-assistant.yml` 只看了命令行。 |
| `src/common/` 的 `status.cppm`（部分）、`exception.cppm`、`exception_impl.cpp`、`defer_op.cppm`、`singleton.cppm`、`blocking_queue.cppm`、`infinity_type.cppm`、`default_values.cppm`（前 80 行）、`third_party.cppm`（前 200 行）、`boost.cppm`、`memory_chunk.cppm` | 通读或抽样 | 由主审本人阅读。 |
| `src/main/query_context_impl.cpp` 第 116 到 270 行、`src/storage/new_txn/new_txn_impl.cpp` 第 2041 到 2143 行和第 4570 到 4622 行、`src/storage/wal/wal_manager_impl.cpp` 第 258 到 400 行、`src/storage/new_txn/new_txn_manager_impl.cpp` 第 286 到 320 行、`src/executor/operator/physical_scan/physical_knn_scan_impl.cpp` 第 845 到 979 行、`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` 第 119 到 200 行 | 通读 | 两条调用链的关键函数，由主审本人阅读。 |
| `src/parser`、`src/planner`、`src/expression`、`src/function`、`src/executor`、`src/scheduler`、`src/main`、`src/network`、`src/admin`、`src/storage` 各子目录 | 每个子目录深入读 3 到 5 个以上核心文件 | 由四个只读子任务分工阅读，每个子任务在第 5 节各小节里单独列出通读、抽样和未读的文件。它们给出的每条证据都带有原文片段，我用脚本逐条核对了「路径、行号、片段」三者一致，核对结果写在第 12 节。 |
| 语言特性统计 | 全量 `grep` | 统计命令与范围见第 4.1 节。统计只说明「出现过多少行」，不等于逐行读过。 |
| 机器生成代码：`src/parser/{parser,lexer,search_parser,search_lexer,expression_parser,expression_lexer}.{cpp,h}`、`location.hh`，`src/network/infinity_thrift/`、`src/network/peer_server_thrift/` | 只看文件头和对外接口 | 共约 8.5 万行，不需要逐行学习，见第 9 节。 |
| `src/unit_test/`（312 个文件，约 13.1 万行） | 抽样 | 通读了 `main.cpp`、`base_test.cppm` 前 140 行和一个测试文件的文件头，其余只做计数。 |
| `third_party/`（1054 个文件）、`ports/` 里的补丁 | 未检查 | 只记录了每个库的用途和引入方式。 |
| `rust_engine/`、`rust_poc/`、`go/`、`gui/`、`python/`、`tools/`、`docs/`、`example/` | 未检查内容 | 只记录目录职责和规模。 |
| 在本机实际编译和运行 | 未做 | 项目要求 Linux、Clang 20、Ninja 和专用构建镜像，本文所有结论都来自静态阅读。 |

## 1. 文件与模块清单

### 1.1 顶层目录

| 目录或文件 | 文件数 | 职责 | 类别 |
|---|---|---|---|
| `src/` | 2025 | C++23 引擎源码，另含单元测试 | 自写，含部分生成代码 |
| `third_party/` | 1054 | 以源码形式随仓库携带的第三方库 | 第三方 |
| `ports/` | 14 | vcpkg 的覆盖端口（overlay port，即替换官方配方的本地配方），给 rocksdb 和 snappy 打补丁 | 第三方配方 |
| `cmake/` | 12 | 打包脚本、5 个交叉编译工具链文件、5 个 vcpkg 三元组文件 | 自写 |
| `thrift/` | 2 | `infinity.thrift`（948 行）和 `peer_server.thrift`（125 行），是 RPC 接口定义 | 自写 |
| `python/` | 218 | Python SDK（`infinity_sdk`）、`infinity_embedded`，以及 `test_pysdk`、`parallel_test`、`restart_test`、`test_cluster` 等测试。`.py` 文件 189 个，约 8.5 万行 | 自写，含 thrift 生成代码 |
| `test/` | 374 | `test/sql/` 下 174 个 `.slt` 文件（约 1.8 万行）和 `test/data/` 测试数据 | 自写 |
| `benchmark/` | 21 | C++ 基准程序 | 自写 |
| `client/` | 7 | 一个 C++ Thrift 客户端示例 | 自写 |
| `rust_engine/` | 475 | Rust 移植版引擎，17 个 crate，394 个 `.rs` 文件，约 33.9 万行 | 自写，非本文范围 |
| `rust_poc/` | 26 | Rust 早期验证代码 | 自写，非本文范围 |
| `go/` | 73 | Go SDK 与基准程序，70 个 `.go` 文件 | 自写，非本文范围 |
| `gui/` | 103 | Web 管理界面（TypeScript） | 自写，非本文范围 |
| `tools/` | 102 | 测试驱动脚本、数据生成脚本、`generate_rpc_code.py` | 自写 |
| `scripts/` | 17 | Dockerfile、`ymake.sh` 构建包装脚本、发布脚本 | 自写 |
| `conf/` | 18 | 各种运行配置（TOML）和 systemd 单元文件 | 自写 |
| `docs/`、`example/` | 14、58 | 文档与 Python 示例 | 自写 |
| `resource/` | 0 | git 子模块，指向分词词典等资源仓库（`.gitmodules:1-3`） | 外部 |

### 1.2 `src/` 的一级子目录

统计口径是扩展名为 `.cpp`、`.cppm`、`.h`、`.hh`、`.y`、`.l` 的文件，行数由 `cat | wc -l` 得到。`src/` 合计 2012 个这类文件，523357 行；其中单元测试占 312 个文件，131487 行。

| 目录 | 文件数 | 行数 | .cpp | .cppm | .h | 职责 | 生成代码 |
|---|---|---|---|---|---|---|---|
| `src/bin` | 3 | 1001 | 1 | 2 | 0 | 进程入口 `infinity_main.cpp`，模块主接口 `infinity_core.cppm`、`infinity.cppm`，以及 `compilation_config.cppm.in` 模板 | `compilation_config.cppm` 由 CMake 的 `configure_file` 生成 |
| `src/main` | 28 | 9825 | 14 | 14 | 0 | 全局上下文、会话、查询上下文、配置、日志、集群管理 | 无 |
| `src/common` | 164 | 39011 | 62 | 73 | 29 | 状态码、异常、类型别名、默认常量、第三方库的模块封装、SIMD、分词器、工具类 | 无 |
| `src/parser` | 319 | 53859 | 100 | 85 | 127 | SQL 语法与词法、抽象语法树、类型系统 | 有，约 2.8 万行 |
| `src/planner` | 194 | 29460 | 90 | 103 | 1 | 绑定器、逻辑计划节点、优化器 | 无 |
| `src/expression` | 45 | 3714 | 22 | 23 | 0 | 绑定后的表达式类层次 | 无 |
| `src/function` | 193 | 19221 | 82 | 111 | 0 | 标量函数、聚合函数、类型转换、表函数 | 无 |
| `src/executor` | 217 | 36839 | 136 | 81 | 0 | 物理计划、物理算子、表达式求值、计划片段 | 无 |
| `src/scheduler` | 9 | 2547 | 4 | 5 | 0 | 任务调度器、片段上下文、片段任务 | 无 |
| `src/storage` | 484 | 120490 | 185 | 298 | 1 | 存储引擎，见下表 | 无 |
| `src/network` | 40 | 70797 | 18 | 18 | 4 | Thrift、PostgreSQL 线协议、HTTP 三种服务端，以及集群节点间通信 | 有，约 5.6 万行 |
| `src/admin` | 2 | 4690 | 1 | 1 | 0 | 管理语句执行器 | 无 |
| `src/metrics` | 2 | 416 | 1 | 1 | 0 | 系统信息采集 | 无 |
| `src/unit_test` | 312 | 131487 | 305 | 6 | 1 | GoogleTest 单元测试 | 无 |
| `src/embedded_infinity` | 0 | 0 | 0 | 0 | 0 | 空目录；同级的 `src/embedded_infinity_ext.cpp.deprecate` 是已停用的旧嵌入式绑定 | 无 |

### 1.3 `src/` 的二级子目录

| 目录 | 文件数 | 行数 | 职责 |
|---|---|---|---|
| `src/common/analyzer` | 105 | 28500 | 分词器：standard、chinese（结巴）、traditional_chinese、japanese、korean、ngram、rag、ik、whitespace、sparsegram、rank_features、用户自定义，另有词干提取与 WordNet 词形还原 |
| `src/common/simd` | 22 | 4552 | SIMD 距离函数与运行时分发 |
| `src/common/utility` | 20 | 2845 | 异常、CRC、延迟执行、自旋锁、基数排序、UUID、随机数 |
| `src/common/memory` | 4 | 465 | 内存块链与字节片 |
| `src/parser/type` | 115 | 9177 | 数据类型体系（逻辑类型、嵌入、稀疏、张量、数组、JSON、日期时间、几何等） |
| `src/parser/statement` | 87 | 3919 | 各类语句的语法树节点 |
| `src/parser/expr` | 47 | 3548 | 各类表达式的语法树节点 |
| `src/parser/table_reference`、`definition`、`stats` | 15、3、3 | 529、459、219 | 表引用、列定义、统计信息 |
| `src/planner/node` | 90 | 6325 | 逻辑计划节点 |
| `src/planner/optimizer` | 23 | 6196 | 优化规则 |
| `src/planner/binder`、`bound`、`subquery`、`cached_node` | 20、7、8、9 | 1458、308、1113、591 | 各子句的绑定器、绑定结果、子查询去关联、结果缓存节点 |
| `src/function/scalar`、`cast`、`aggregate`、`table` | 124、28、12、13 | 9323、4812、2168、1071 | 四类函数 |
| `src/executor/operator` | 193 | 28495 | 物理算子 |
| `src/executor/expression`、`fragment` | 6、2 | 931、203 | 表达式求值器、计划片段 |
| `src/network/http` | 2 | 1989 | HTTP 检索请求解析 |
| `src/network/infinity_thrift`、`peer_server_thrift` | 4、4 | 50178、6152 | Thrift 编译器 0.24.0 生成的代码 |
| `src/storage/knn_index` | 99 | 28761 | 向量索引，下分 `knn_hnsw`（19 个文件，6393 行）、`knn_ivf`（13，3677）、`knn_flat`（11，1927）、`knn_diskann`（9，3552）、`sparse`（12，3229）、`emvb`（13，2663）、`plaid`（11，5498）、`smve`（4，521）、`multivector`（2，170） |
| `src/storage/invertedindex` | 143 | 19906 | 全文倒排索引，下分 `search`（48，7033）、`format`（36，3411）、`fst`（9，2207）、`common`（12，2412） |
| `src/storage/new_txn` | 17 | 16206 | 事务与事务管理器 |
| `src/storage/catalog` | 38 | 13379 | 元数据目录，其中 `catalog/meta` 25 个文件，7915 行 |
| `src/storage/column_vector` | 17 | 10218 | 列向量、值、变长缓冲、一元和二元运算模板 |
| `src/storage/common` | 21 | 4989 | 存储公共结构 |
| `src/storage/wal` | 8 | 4892 | 预写日志 |
| `src/storage/buffer` | 32 | 4442 | 缓冲管理器，其中 `file_worker` 26 个文件，3035 行 |
| `src/storage/definition` | 24 | 3436 | 表定义与各种索引定义 |
| `src/storage/bg_task` | 20 | 2852 | 后台任务（压缩、内存索引转储、优化、周期触发） |
| `src/storage/io` | 20 | 2690 | 虚拟文件存储、本地文件句柄、S3 客户端 |
| `src/storage/secondary_index` | 7 | 2202 | 二级索引 |
| `src/storage/persistence` | 8 | 1437 | 把小文件合并成对象的持久化管理器 |
| `src/storage/fast_rough_filter` | 8 | 1251 | 最小最大值过滤与概率过滤 |
| `src/storage/tracer`、`meta`、`json_index`、`compaction` | 5、2、3、2 | 542、246、236、129 | 内存索引追踪、元信息、JSON 索引、压缩对齐 |

### 1.4 第三方代码的三种引入方式

| 方式 | 库 | 证据 |
|---|---|---|
| vcpkg 清单模式（由 `find_package` 发现） | abseil、arrow（含 parquet）、boost、cli11、fastpfor、fmt、gtest、inih、jemalloc、libevent、lz4、magic-enum、nlohmann-json、oatpp、openssl、parallel-hashmap、pcre2、pugixml、re2、roaring、rocksdb、simde、simdjson、spdlog、thrift、zlib、zstd、vit-vit-ctpl 等 | `vcpkg.json:8-47`，`CMakeLists.txt:93-131` |
| 仓库内源码加 `add_subdirectory` | mlas（矩阵乘法）、newpfor、zsv（CSV 解析）、ijma（日文分词）、opencc（简繁转换）、minio-cpp、curlpp、curl | `third_party/CMakeLists.txt:4-30` |
| 仓库内纯头文件，只加包含路径 | cppjieba、pgm（学习索引）、tomlplusplus、xor_singleheader、base64、eigen-3.4.0、darts | `src/CMakeLists.txt:297-313` |

## 2. 构建系统知识点（I-CMK）

结论先行：这个工程的构建只支持一种组合，即 CMake 4.0.3 以上、Ninja 生成器、Clang 20 以上、libstdc++ 15、vcpkg 清单模式，并且实际只在专用的 Docker 构建镜像里进行。活动代码里没有任何生成器表达式，仅有的几处 `$<...>` 都在注释里。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-CMK-01 | `cmake_minimum_required` 的版本区间写法 | `CMakeLists.txt:1` | `cmake_minimum_required(VERSION 4.0.3...4.3.4)`。三个点表示「最低版本到已验证的最高策略版本」。 | CMake 基础 |
| I-CMK-02 | `cmake_policy` 显式设置策略 | `CMakeLists.txt:3` | `cmake_policy(SET CMP0167 OLD)`，保留旧的 FindBoost 模块行为。 | CMake 基础 |
| I-CMK-03 | 用实验性开关启用 `import std` | `CMakeLists.txt:7-13` | `set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-...")`。这个 UUID 随 CMake 版本变化，所以按版本区间给了两个值。第 9 行写的是带条件的 `else(...)` 而不是 `elseif(...)`，CMake 会忽略 `else` 的参数，因此区间之外的版本都会走第二个分支。 | C++ 模块构建 |
| I-CMK-04 | 让目标默认可以 `import std` | `CMakeLists.txt:35-38` | `CMAKE_CXX_STANDARD 23`、`CMAKE_CXX_STANDARD_REQUIRED ON`、`CMAKE_CXX_EXTENSIONS ON`、`CMAKE_CXX_MODULE_STD ON`。 | C++ 模块构建 |
| I-CMK-05 | 模块构建强制要求 Ninja 生成器 | `CMakeLists.txt:40-42` | `if (NOT CMAKE_GENERATOR STREQUAL "Ninja") message(FATAL_ERROR ...)`。只有 Ninja 支持 C++ 模块的依赖扫描。 | C++ 模块构建 |
| I-CMK-06 | 给 libstdc++ 提供标准库模块清单 | `.github/workflows/x64-x64-libstdc++.modules.json:1-16`，`.github/workflows/tests.yml:184` | 清单把逻辑名 `std` 和 `std.compat` 映射到 `bits/std.cc` 和 `bits/std.compat.cc`，配置时通过 `-DCMAKE_CXX_STDLIB_MODULES_JSON=...` 传入。 | C++ 模块构建 |
| I-CMK-07 | `FILE_SET ... TYPE CXX_MODULES` 声明模块接口文件 | `src/CMakeLists.txt:252-282` | `target_sources(infinity_core PUBLIC FILE_SET core_cxx_modules TYPE CXX_MODULES FILES ${main_cppm} ...)`。所有 `.cppm` 放进这个文件集。 | C++ 模块构建 |
| I-CMK-08 | 把 `*_impl.cpp` 也放进模块文件集 | `src/CMakeLists.txt:269-280`，`src/CMakeLists.txt:22` | 注释写着 `# for cmake bug`。实现单元先被 `list(FILTER ... EXCLUDE REGEX .*_impl.cpp)` 从普通源文件里剔除，再加入 `CXX_MODULES` 文件集，因为它们是模块分区实现单元，需要参与依赖扫描。 | C++ 模块构建 |
| I-CMK-09 | `file(GLOB_RECURSE ... CONFIGURE_DEPENDS ...)` 收集源文件 | `src/CMakeLists.txt:5-9` | 每个子目录收集三组：普通 `.cpp`、`*_impl.cpp`、`.cppm`。`CONFIGURE_DEPENDS` 让构建时重新检查文件列表。 | CMake 基础 |
| I-CMK-10 | `configure_file` 把构建信息写进模块源文件 | `src/CMakeLists.txt:1`，`src/bin/compilation_config.cppm.in:21-30` | `#define VERSION_MAJOR @infinity_VERSION_MAJOR@`，`@变量@` 在配置阶段被替换。 | CMake 基础 |
| I-CMK-11 | 库目标与可执行目标的划分 | `src/CMakeLists.txt:238`、`315`、`411`，`src/parser/CMakeLists.txt:25-38` | 四个核心目标：静态库 `infinity_core`（几乎全部代码）、静态库 `sql_parser`、可执行文件 `infinity`、可执行文件 `unit_test`（输出名改为 `test_main`）。`sql_parser` 反过来 `PRIVATE` 链接 `infinity_core`，目的是访问它的模块。 | CMake 目标 |
| I-CMK-12 | `target_link_libraries` 使用导入目标 | `src/CMakeLists.txt:330-375` | 例如 `RocksDB::rocksdb`、`Arrow::arrow_static`、`thrift::thrift`、`Boost::asio`。同一清单里还混有直接写文件名的 `miniocpp.a`、`resolv.a`、`atomic.a`、`libstdc++exp.a`。 | CMake 目标 |
| I-CMK-13 | `target_include_directories`、`target_link_directories`、`add_dependencies` | `src/CMakeLists.txt:294-313`、`376-381`、`328` | `add_dependencies(infinity miniocpp curlpp_static libcurl_static)` 保证第三方子目录先构建。 | CMake 目标 |
| I-CMK-14 | `set_target_properties` 修改输出文件名 | `src/CMakeLists.txt:422` | `set_target_properties(unit_test PROPERTIES OUTPUT_NAME test_main)`。 | CMake 目标 |
| I-CMK-15 | `target_compile_options` 只给测试目标放宽警告 | `src/CMakeLists.txt:470-475` | `-Wno-sign-compare` 只作用于 `unit_test`。 | 编译选项 |
| I-CMK-16 | 全局警告策略：警告即错误 | `CMakeLists.txt:292` | `-Wall -Werror -Wno-asm-operand-widths -Wno-unused-command-line-argument -Wno-deprecated-declarations -Wextra -Wno-unused-parameter -Wno-unused-private-field -pthread -fcolor-diagnostics` | 编译选项 |
| I-CMK-17 | 三种构建类型与各自的优化级别 | `CMakeLists.txt:229-290` | Release 是 `-O3 -DNDEBUG`，RelWithDebInfo 是 `-O2 -g -DNDEBUG`，Debug 是 `-O0 -g`，其他类型直接报错。 | 编译选项 |
| I-CMK-18 | 三种消毒器（sanitizer，运行时错误检测工具）与互斥规则 | `CMakeLists.txt:225-227`、`253-284` | `ENABLE_SANITIZER_ADDRESS`、`ENABLE_SANITIZER_THREAD`、`ENABLE_SANITIZER_UNDEFINED`。地址消毒器与线程消毒器不能同时开；开启 jemalloc 时全部禁用；只在 Debug 下生效。 | 编译选项 |
| I-CMK-19 | 源码级覆盖率插桩 | `CMakeLists.txt:244-246`，`.github/workflows/tests.yml:290-291` | `-fprofile-instr-generate -fcoverage-mapping`，再用 `llvm-profdata merge` 和 `llvm-cov export` 生成报告。 | 编译选项 |
| I-CMK-20 | 链接器选择 | `CMakeLists.txt:63-65`，`cmake/toolchains/x86_64-linux-v3.cmake:23` | 本机编译用 `-fuse-ld=mold`，交叉编译用 `-fuse-ld=lld-20`。 | 链接 |
| I-CMK-21 | 静态链接 C++ 运行库 | `CMakeLists.txt:91`，`cmake/triplets/x64-linux-v3.cmake:2-3` | `-static-libstdc++ -static-libgcc`；vcpkg 三元组设置 `VCPKG_LIBRARY_LINKAGE static`。最终产物是单个可执行文件。 | 链接 |
| I-CMK-22 | 位置无关代码 | `CMakeLists.txt:320` | `-fPIC`。 | 编译选项 |
| I-CMK-23 | 按处理器架构设置变量并启用 SIMDe | `CMakeLists.txt:78-89` | `CMAKE_SYSTEM_PROCESSOR MATCHES "^aarch64.*"` 时设 `ARM64`，并加 `-DSIMDE_ENABLE_NATIVE_ALIASES`，让 x86 的内建函数名在 ARM 上映射到 NEON。 | 跨平台 |
| I-CMK-24 | `-march=native` 与交叉编译判断 | `CMakeLists.txt:296-298` | `if (NOT CMAKE_CROSSCOMPILING) add_compile_options(-march=native)`。 | 编译选项 |
| I-CMK-25 | `execute_process` 在配置阶段运行外部命令 | `CMakeLists.txt:55`、`166-181`、`300-303` | 读取编译器版本、git 分支名和提交号、内核是否支持高效的非对齐访问。 | CMake 基础 |
| I-CMK-26 | `string(REGEX REPLACE ...)` 与 `VERSION_GREATER_EQUAL` | `CMakeLists.txt:56-57` | 从 `clang --version` 输出里提取版本号，低于 20 时报错（第 74 行）。 | CMake 基础 |
| I-CMK-27 | `option`、缓存变量、`add_definitions` | `CMakeLists.txt:199`、`219-220`、`309-318` | `option(ENABLE_JEMALLOC ...)`；`ADD_DEFINITIONS(-D INFINITY_DEBUG)`；`INDEX_BUILD_METHOD` 不等于 `Variant` 时定义 `INDEX_HANDLER`。 | CMake 基础 |
| I-CMK-28 | `find_package` 的 CONFIG 模式与 `pkg_check_modules` | `CMakeLists.txt:93-131`、`206` | `find_package(RocksDB CONFIG REQUIRED)`；jemalloc 通过 `pkg_check_modules(JEMALLOC REQUIRED jemalloc)` 查找，再直接链接 `libjemalloc_pic.a`（第 207 行）。 | 依赖管理 |
| I-CMK-29 | vcpkg 工具链文件的自动探测 | `CMakeLists.txt:16-28` | 依次读环境变量 `CMAKE_TOOLCHAIN_FILE` 和 `VCPKG_ROOT`。 | 依赖管理 |
| I-CMK-30 | vcpkg 清单、基线与覆盖端口 | `vcpkg.json:7`，`CMakeLists.txt:31`，`ports/rocksdb/portfile.cmake` | `builtin-baseline` 固定全部依赖的版本；`VCPKG_OVERLAY_PORTS` 指向仓库里的 `ports/`。 | 依赖管理 |
| I-CMK-31 | 自定义三元组和链式工具链 | `cmake/triplets/x64-linux-v3.cmake:1-13`，`cmake/toolchains/x86_64-linux-v3.cmake:4-24` | 三元组用 `VCPKG_CHAINLOAD_TOOLCHAIN_FILE` 指向工具链文件；工具链文件设置 `CMAKE_SYSTEM_NAME`、`--target=`、`-march=x86-64-v3`、`--sysroot=`、`--gcc-toolchain=` 和 `CMAKE_FIND_ROOT_PATH_MODE_*`。 | 交叉编译 |
| I-CMK-32 | x86-64 微架构级别 v1 到 v4 | `cmake/toolchains/` 下 4 个 `x86_64-linux-v*.cmake`，`AGENTS.md:59-63` | v2 对应 SSE4.2，v3 对应 AVX2，v4 对应 AVX-512。测试用 v2 镜像，发布用 v3 镜像。 | 交叉编译 |
| I-CMK-33 | `add_subdirectory(... EXCLUDE_FROM_ALL)` 与关闭第三方警告 | `CMakeLists.txt:327-328`，`third_party/CMakeLists.txt:1` | 第三方目录先执行 `add_compile_options(-Wno-everything)`。 | CMake 基础 |
| I-CMK-34 | 安装规则与 CPack 打包 | `cmake/Packaging.cmake:33-36`、`62-70`，`CMakeLists.txt:343-347` | `install(TARGETS infinity DESTINATION bin)`；`CPACK_GENERATOR "RPM;DEB;TGZ"`；`include(CPack)`。当变量 `SKBUILD` 为真时提前 `return()`。 | 打包 |
| I-CMK-35 | `list(APPEND CMAKE_MODULE_PATH ...)` 与 `include(Packaging)` | `CMakeLists.txt:196`、`347` | 让 `include` 能找到 `cmake/Packaging.cmake`。 | CMake 基础 |
| I-CMK-36 | 编译器启动器（缓存编译结果） | `.github/workflows/tests.yml:184` | `-DCMAKE_C_COMPILER_LAUNCHER=sccache -DCMAKE_CXX_COMPILER_LAUNCHER=sccache`，只在持续集成里使用。 | 构建加速 |
| I-CMK-37 | 构建镜像与 `ymake.sh` 包装脚本 | `scripts/Dockerfile_infinity_builder_ubuntu22:1-62`，`scripts/ymake.sh:209-246`，`AGENTS.md:84-123` | 镜像里装有 CMake 4.2.5、Ninja 1.13.2、LLVM 20、mold 2.41.0、flex、bison、GCC 15 交叉工具链和预编译好的 vcpkg 依赖。`ymake.sh d` 构建 Debug，`rd` 构建 RelWithDebInfo，`r` 构建 Release。 | 构建环境 |
| I-CMK-38 | 代码格式规范 | `.clang-format:1-17`，`lefthook.yml:93-109` | 基于 LLVM 风格，缩进 4 格，行宽 150，模板声明后强制换行。提交钩子用 `clang-format-20`，并排除生成的解析器文件。 | 代码规范 |
| I-CMK-39 | 生成器表达式只出现在注释里 | `src/CMakeLists.txt:340`，`benchmark/common/CMakeLists.txt:32` | `# $<IF:$<BOOL:${ARM64}>,opencc,>` 和 `# ... $<$<COMPILE_LANGUAGE:CXX>:-march=native>`。读者需要认得这种语法，但项目当前没有启用它。 | CMake 进阶 |
| I-CMK-40 | 持续集成流程 | `.github/workflows/tests.yml:136-204`、`206-304`、`308-386` | 先在构建镜像里编译 `infinity` 与 `test_main`，再分别跑单元测试（`./test_main --gtest_filter=-*SLOW_*`）、sqllogictest（`tools/sqllogictest.py`）和 Python 测试。单元测试需要一个 MinIO 容器。 | 持续集成 |

CMake 文件里还有两处值得读者留意的不规范写法，它们说明「能构建通过」不等于「写法正确」。第一处是 `CMakeLists.txt:150` 的 `find_path(GLOB SIMDE_INCLUDE_DIRS ...)`，它实际上把结果存进了名为 `GLOB` 的变量。第二处是 `CMakeLists.txt:322-325`，这段默认构建类型的设置永远不会生效，因为第 212 到 221 行已经设置过 `CMAKE_BUILD_TYPE`。

## 3. C++20 模块的组织方式（I-MOD）

结论先行：除解析器目录外，所有自写代码都属于同一个命名模块 `infinity_core`，每个 `.cppm` 文件是它的一个分区，每个 `*_impl.cpp` 文件是对应的实现分区。项目没有使用 `module :private;`。

统计范围是 `src/` 下的 `.cpp`、`.cppm`、`.h` 文件，排除 `unit_test`、`infinity_thrift`、`peer_server_thrift` 三个目录，命令是 `/usr/bin/grep -rE '<模式>' src --include='*.cpp' --include='*.cppm' --include='*.h' --exclude-dir=...`。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-MOD-01 | 模块分区接口单元 | `src/common/status.cppm:15` | `export module infinity_core:status;`。`^export module ` 一共匹配 816 个文件，其中 729 个是 `infinity_core:` 开头的分区（全仓库含单元测试是 737 个）。 | 模块 |
| I-MOD-02 | 模块分区实现单元与命名约定 | `src/storage/new_txn/new_txn_impl.cpp:15` | `module infinity_core:new_txn.impl;`。分区名是接口分区名加 `.impl` 后缀。除单元测试外有 589 个实现单元，其中 588 个遵循这个后缀。实现单元第一步是 `import :new_txn;` 引入自己的接口分区。 | 模块 |
| I-MOD-03 | 主模块接口单元与再导出 | `src/bin/infinity.cppm:1-3`，`src/bin/infinity_core.cppm:1-3` | `export module infinity_core;` 只有一行 `export import :core;`；`:core` 分区（703 行）用约 700 条 `export import :分区名;` 把所有分区汇总导出。`^export import ` 只出现在这两个文件里，共 701 行。 | 模块 |
| I-MOD-04 | 导入同一模块的其他分区 | `src/common/utility/exception.cppm:19` | `import :status;`。`^import :` 共 8460 行，分布在 1202 个文件里。分区之间的依赖全部靠这种写法表达。 | 模块 |
| I-MOD-05 | `import std;` 与 `import std.compat;` | `src/common/utility/exception.cppm:21`，`src/common/infinity_type.cppm:3` | 前者出现在 453 个文件，后者出现在 252 个文件。`std.compat` 额外把 C 库名字（如 `uint8_t`、`size_t`）放进全局命名空间，所以 `infinity_type.cppm` 可以直接写 `using u8 = uint8_t;`。 | 模块 |
| I-MOD-06 | 全局模块片段（global module fragment，即 `module;` 到模块声明之间只能放预处理指令的区域） | `src/common/third_party.cppm:15-135`，`src/common/boost.cppm:15-42` | `module;` 之后用 `#include` 引入第三方头文件，再写 `export module third_party;`。`^module;` 出现在 476 个文件里。 | 模块 |
| I-MOD-07 | 用 `export namespace` 加 `using` 把第三方库包装成模块 | `src/common/third_party.cppm:139-173`，`src/common/boost.cppm:44-72` | `export namespace fmt { using ::fmt::format; ... }`。全工程通过 `import third_party;`（344 个文件）使用 fmt、spdlog、rocksdb、thrift、nlohmann、simdjson、arrow、minio 等库，而不是到处 `#include`。 | 模块 |
| I-MOD-08 | `export { ... }` 导出块 | `src/common/infinity_type.cppm:7-36`，`src/common/default_values.cppm:23` | 把一组 `using` 别名或 `constexpr` 常量一次性导出。全工程只有 3 处。 | 模块 |
| I-MOD-09 | 逐个声明加 `export` 关键字 | `src/common/utility/exception.cppm:27`、`37`、`65` | `export bool GetPrintStacktrace()`、`export class RecoverableException`、`export void RecoverableError(...)`。没有 `export` 的名字（如第 25 行的 `print_stacktrace`）具有模块链接，其他分区导入后仍可见，模块外不可见。 | 模块 |
| I-MOD-10 | 解析器目录的「头文件加薄模块」形式 | `src/parser/CMakeLists.txt:17-28`，`src/parser/type/serialize.h:26` | `src/parser` 保留 `.h` 加 `.cpp` 的传统形式，每个头文件另配一个独立的小命名模块（例如 `export module select_statement;`、`export module data_type;`、`export module internal_types;`），供 `infinity_core` 导入。因此在 `infinity_core` 的代码里会看到 `import data_type;` 这种不带冒号的导入。 | 模块 |
| I-MOD-11 | 模块与宏的边界 | `src/main/logger.cppm:54-79`，`src/unit_test/base_test.cppm:16-18` | 模块不能导出宏，所以日志接口写成 `export inline void LOG_INFO(const std::string &msg)` 这样的内联函数。需要宏的地方（例如 GoogleTest 的 `TEST_F`）必须在全局模块片段里 `#include "unit_test/gtest_expand.h"`。 | 模块 |
| I-MOD-12 | 在全局模块片段里屏蔽标准库头文件 | `src/common/third_party.cppm:22-68` | 先 `import std.compat;`，再定义 `_GLIBCXX_VECTOR` 等头文件保护宏，让后面的第三方头文件不再重复包含 libstdc++ 的头文件。注释写着 `// wait for clang fix`，这是针对 Clang 20 的变通做法。 | 模块 |
| I-MOD-13 | 模板代码必须写在接口分区里 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:51-52`，第 1.3 节的统计 | `knn_index` 目录有 76 个 `.cppm`，只有 23 个 `.cpp`，原因是类模板的定义需要对导入方可见。 | 模块 |
| I-MOD-14 | 单元测试也是 `infinity_core` 的实现分区 | `src/unit_test/storage/wal/wal_entry_ut.cpp:19-21`，`src/CMakeLists.txt:414-420` | `module infinity_core:ut.wal_entry;` 加 `import :ut.base_test;`。这样测试可以访问没有导出的内部名字。 | 模块 |

## 4. C++ 语言特性知识点

### 4.1 使用量统计

下表的范围与第 3 节相同：`src/` 下的 `.cpp`、`.cppm`、`.h`，排除 `unit_test`、`infinity_thrift`、`peer_server_thrift`，但包含 `src/parser` 里由 flex 和 bison 生成的文件。数字是匹配到的行数和文件数，只能说明「这个特性出现得多不多」，不能说明每一处都读过。

| 特性（grep 模式） | 行数 | 文件数 | 备注 |
|---|---|---|---|
| `std::shared_ptr` | 6478 | 789 | 最常见的所有权形式 |
| `std::vector` | 4768 | 690 | |
| `std::make_shared` | 2855 | 320 | |
| `fmt::format` | 2786 | 322 | `std::format` 只有 42 行 |
| `Status::` | 2580 | 270 | |
| `UnrecoverableError` | 2391 | 334 | |
| `std::move` | 2294 | 483 | |
| `std::unique_ptr` | 1986 | 407 | |
| `template *<` | 1964 | 283 | 其中 `template <>` 全特化 738 行 |
| `static_cast` | 1946 | 304 | |
| ` final` | 1546 | 277 | |
| `std::make_unique` | 1513 | 199 | |
| `LOG_(TRACE\|INFO\|DEBUG\|WARN\|ERROR\|CRITICAL)` | 1276 | 173 | |
| `#define ` | 1045 | 152 | 相当一部分来自生成的解析器 |
| `constexpr` | 1020 | 162 | 其中 `if constexpr` 299 行 |
| `override` | 990 | 241 | |
| `[[nodiscard]]` | 908 | 229 | |
| `RecoverableError` | 826 | 200 | |
| `std::lock_guard\|std::unique_lock\|std::shared_lock\|std::scoped_lock` | 711 | 98 | |
| `std::string_view` | 674 | 99 | |
| `auto \[`（结构化绑定） | 587 | 130 | |
| `reinterpret_cast` | 585 | 108 | |
| `std::mutex` | 453 | 96 | `std::shared_mutex` 113 行 |
| `virtual ` | 460 | 133 | |
| `_mm256_` | 355 | 10 | AVX2 内建函数 |
| `std::optional` | 287 | 80 | |
| `noexcept` | 271 | 50 | |
| `_mm_[a-z]` | 279 | 11 | SSE 内建函数 |
| `rocksdb::` | 188 | 8 | |
| `std::span` | 150 | 41 | |
| `_mm512_` | 139 | 3 | AVX-512 内建函数 |
| `dynamic_cast` | 118 | 30 | |
| `try *\{` / `catch *\(` | 118 / 135 | 46 / 41 | `throw ` 只有 47 行，因为抛出被封装在两个函数里 |
| `std::atomic` | 112 | 62 | `memory_order` 74 行 |
| `std::thread` | 106 | 46 | 没有 `std::jthread` |
| `static_assert` | 105 | 46 | |
| `requires` | 66 | 38 | `concept X =` 定义 23 处 |
| `std::visit` | 44 | 9 | `std::variant` 14 行 |
| `std::ranges\|std::views` | 36 | 21 | |
| `typename...` | 25 | 10 | |
| `operator<=>` | 13 | 7 | |
| `consteval` | 2 | 2 | |
| `co_await\|co_return\|co_yield` | 0 | 0 | 项目没有使用协程 |
| `std::expected` | 0 | 0 | 项目没有使用 |
| `^module :private` | 0 | 0 | 项目没有使用私有模块片段 |
| `SharedPtr<`、`UniquePtr<` | 0 | 0 | 见 I-LANG-01 |
| `this auto`（显式对象参数） | 0 | 0 | 项目没有使用 |

### 4.2 类型别名体系与基础语法（I-LANG）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-LANG-01 | 项目自定义的类型别名只有基本数值类型和标识符类型，智能指针和容器直接用 `std::` 原名 | `src/common/infinity_type.cppm:8-35` | 全部别名：`i8`、`i16`、`i32`、`i64`、`u8`、`u16`、`u32`、`u64`、`idx_t`（等于 `u64`）、`f32`、`f64`、`TxnTimeStamp`、`TransactionID`（两者都是 `uint64_t`）、`SegmentID`、`ChunkID`（`uint32_t`）、`BlockID`（`uint16_t`）、`ColumnID`（`uint64_t`）、`BlockOffset`（`uint16_t`）、`SegmentOffset`（`uint32_t`）。`SharedPtr<`、`UniquePtr<`、`MakeShared` 这些旧别名在当前源码里匹配数为 0。 | 类型别名 |
| I-LANG-02 | SQL 值类型的别名 | `src/storage/secondary_index/secondary_index_data.cppm:38-50` | `BooleanT`、`TinyIntT`、`SmallIntT`、`IntegerT`、`BigIntT`、`FloatT`、`DoubleT`、`DateT`、`TimeT`、`DateTimeT`、`TimestampT`、`VarcharT`、`JsonTermT` 等以 `T` 结尾的别名定义在 `src/parser/type/` 下，模板代码用它们做类型分派。 | 类型别名 |
| I-LANG-03 | 用 `constexpr` 定义全局常量 | `src/common/default_values.cppm:49-51`、`69-72`、`82-83` | `constexpr i64 DEFAULT_BLOCK_CAPACITY = 8192;`、`constexpr u64 BLOCK_OFFSET_SHIFT = 13;`、`constexpr size_t DEFAULT_SEGMENT_CAPACITY = 1024 * 8192;`、`constexpr TxnTimeStamp UNCOMMIT_TS = std::numeric_limits<u64>::max();`。 | 常量表达式 |
| I-LANG-04 | 带底层类型的 `enum class` | `src/common/status.cppm:25` | `export enum class ErrorCode : long`，错误码按千位分组（1xxx 配置，2xxx 认证，3xxx 语法，依此类推），共约 178 个枚举值。`enum class` 共 148 行。 | 枚举 |
| I-LANG-05 | 结构化绑定配合带初始化的 `if` | `src/network/infinity_thrift_service_impl.cpp:202`，`src/main/query_context_impl.cpp:619` | `auto [infinity, status] = GetInfinityBySessionID(...)`；`if (auto status = ...CommitTxn(new_txn); !status.ok())`。 | 现代语法 |
| I-LANG-06 | `[[nodiscard]]`、`[[likely]]`、`[[fallthrough]]`、`[[maybe_unused]]` 属性 | `src/common/utility/exception.cppm:40`，`src/function/cast/json_cast.cppm:42`，`src/network/http/http_search_impl.cpp:242` | `[[nodiscard]] inline const char *what() const noexcept override`。`[[likely]]` 和 `[[unlikely]]` 合计 79 行。 | 属性 |
| I-LANG-07 | `std::source_location` 作为默认实参记录调用位置 | `src/common/utility/exception.cppm:65-67` | `const char *file_name = std::source_location::current().file_name()`。默认实参在调用点求值，所以记录的是调用者的文件名和行号。 | C++20 |
| I-LANG-08 | `std::stacktrace` 打印调用栈 | `src/common/utility/exception_impl.cpp:48` | `LOG_CRITICAL(to_string(std::stacktrace::current()));`。这是 C++23 特性，需要链接 `libstdc++exp.a`（`src/CMakeLists.txt:374`）。 | C++23 |
| I-LANG-09 | 三路比较运算符 | `src/planner/column_binding.cppm:29`，`src/storage/wal/log_file.cppm:34`，`src/common/utility/string.h:131` | `friend auto operator<=>(const ColumnBinding &lhs, const ColumnBinding &rhs) = default;`；手写版本返回 `std::strong_ordering`。 | C++20 |
| I-LANG-10 | `std::optional`、`std::variant`、`std::visit`、`std::holds_alternative`、`std::get`、`std::monostate` | `src/main/infinity.cppm:269`，`src/main/infinity_impl.cpp:83-88`，`src/storage/fast_rough_filter/min_max_data_filter.cppm:145` | `std::variant<std::unique_ptr<QueryContext>, QueryResult> GetQueryContext(...)`，再用宏 `GET_QUERY_CONTEXT` 里的 `std::holds_alternative` 和 `std::get` 分支处理。 | 词汇类型 |
| I-LANG-11 | `std::span` 与 `std::string_view` 作为非拥有视图 | `src/network/infinity_thrift_service_impl.cpp:3291`，`src/common/default_values.cppm:35` | `const std::span<const char> data = column_vector->GetVarcharInner(data_value);`；`constexpr std::string_view COLUMN_NAME_ROW_ID = "__rowid";`。 | 词汇类型 |
| I-LANG-12 | `std::ranges` 算法 | `src/planner/logical_planner_impl.cpp:711`，`src/storage/knn_index/knn_ivf/ivf_index_data_impl.cpp:215`，`src/storage/column_vector/value_impl.cpp:1036` | `std::ranges::sort(...)`、`std::ranges::sample(...)`、`std::ranges::equal(...)`、`std::ranges::find(...)`。项目只用范围算法，几乎不用视图管道。 | C++20 |
| I-LANG-13 | `std::bit_cast` 把浮点数转成可排序的整数 | `src/storage/json_index/json_flattener_impl.cpp:28` | `uint64_t sortable_bits = std::bit_cast<uint64_t>(value) ^ (uint64_t{1} << 63);`。需要理解 IEEE 754 的符号位。 | C++20 与位运算 |
| I-LANG-14 | `std::from_chars` 做无区域设置的字符串转数字 | `src/function/cast/varchar_cast.cppm:189` | `auto [ptr, ec] = std::from_chars(source.short_.data_,` | 标准库 |
| I-LANG-15 | `std::flat_set`（C++23 的有序扁平容器） | `src/storage/catalog/kv_store_impl.cpp:235` | `std::flat_set<std::string> local_live_files_set{local_live_files};`。 | C++23 |
| I-LANG-16 | `std::make_unique_for_overwrite` 分配不做值初始化的数组 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:126` | `auto d_ptr = std::make_unique_for_overwrite<DistanceType[]>(result_n);`。 | C++20 |
| I-LANG-17 | `std::erase_if`、`std::exchange`、`std::tie` | `src/storage/invertedindex/search/heap_blockmax_wand_iterator_impl.cpp:338`，`src/common/utility/defer_op.cppm:29`，`src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:896` | `std::tie(result_n1, d_ptr, l_ptr) = hnsw_handler->SearchIndex<...>(...)`。 | 标准库 |
| I-LANG-18 | `std::endian` 的编译期字节序判断 | `src/common/utility/uuid.cppm:23` | `if constexpr (std::endian::native == std::endian::little)`。 | C++20 |
| I-LANG-19 | 为自定义类型特化 `std::hash` | `src/parser/type/complex/row_id.h:100` | `struct std::hash<infinity::RowID>`。 | 模板特化 |
| I-LANG-20 | 打包结构体 `__attribute__((packed))` | `src/parser/type/heterogenous/integer_mixed_type.h:22` | `struct __attribute__((packed)) IntegerMixedType : public BaseMixedType`。需要理解对齐与填充。 | 编译器扩展 |
| I-LANG-21 | 继承、虚函数、`override`、`final` 的常规用法 | `src/network/thrift_server_impl.cpp:46-50`，`src/unit_test/base_test.cppm:49` | `class InfinityServiceCloneFactory final : public ...IfFactory`，成员函数写 `... final { return new InfinityThriftService; }`。 | 面向对象 |
| I-LANG-22 | `std::enable_shared_from_this` | `src/storage/new_txn/new_txn.cppm:148`，`src/storage/new_txn/new_txn_impl.cpp:2073` | `class NewTxn : public std::enable_shared_from_this<NewTxn>`，提交时用 `shared_from_this()` 把自己交给事务管理器。同样用法见 `PhysicalOperator`、`BaseExpression`、`BaseMemIndex`、`BuiltinFunctions`。 | 智能指针 |
| I-LANG-23 | 四种显式类型转换各自的使用场景 | `src/main/query_context_impl.cpp:130`，`src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:523`、`969` | 已知动态类型时用 `static_cast` 向下转型；不确定时用 `dynamic_cast` 并判空；把缓冲区内存当作对象读取时用 `reinterpret_cast<const HnswHandlerPtr *>(index_handle.GetData())`。 | 类型转换 |
| I-LANG-24 | 函数式宏仍然存在 | `src/main/infinity_impl.cpp:83-88` | `#define GET_QUERY_CONTEXT(result, query_context_ptr) ...`，宏体里含 `return`，会改变调用函数的控制流。 | 宏 |
| I-LANG-25 | `extern "C"` 与 C 库接口 | `src/bin/infinity_main.cpp:19`、`175` | `#include <jemalloc/jemalloc.h>` 后调用 `mallctl("prof.dump", ...)`。`extern "C"` 共 54 行，主要在第三方移植代码和生成代码里。 | C 互操作 |

### 4.3 模板、概念与编译期计算（I-TPL）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-TPL-01 | 用折叠表达式定义「属于某几种类型之一」的概念 | `src/storage/column_vector/column_vector.cppm:975-976` | `template <typename T, typename... U> concept IsAnyOf = (std::same_as<T, U> \|\| ...);`。这个概念在全工程被大量复用。 | 概念 |
| I-TPL-02 | 带返回类型约束的 `requires` 表达式 | `src/storage/knn_index/knn_hnsw/hnsw_common.cppm:37-42` | `concept DataIteratorConcept = requires(Iterator iter) { { iter.Next() } -> std::same_as<std::optional<std::pair<RtnType, LabelType>>>; ... };`。 | 概念 |
| I-TPL-03 | 用「是否存在嵌套类型」做概念 | `src/storage/knn_index/knn_hnsw/hnsw_common.cppm:135`，`src/storage/knn_index/knn_hnsw/dist_func_lsg_wrapper.cppm:122` | `concept SplitIter = requires(Iter iter) { typename Iter::Split; };`。 | 概念 |
| I-TPL-04 | 标准库概念直接作模板形参约束 | `src/planner/optimizer/index_scan/filter_expression_push_down_helper_impl.cpp:47`、`51`、`160` | `template <std::integral T>`、`template <std::floating_point T>`、`requires std::integral<T> or std::floating_point<T>`。 | 概念 |
| I-TPL-05 | 成员函数上的尾置 `requires` 子句做重载选择 | `src/storage/knn_index/merge_knn.cppm:61`、`64`，`src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:767`、`773` | `requires(!use_threshold)` 与 `requires(use_threshold)` 两个版本；`requires(sq_bits == 8)` 与 `requires(sq_bits == 4)`。 | 概念 |
| I-TPL-06 | 类型列表与概念组合做类型分类 | `src/storage/fast_rough_filter/filter_value_type_classification.cppm:33-58`、`82-103` | 用可变参数模板定义类型列表和拼接，再定义 `IsAnyOfList`、`CanBuildMinMaxFilter`、`CanBuildBloomFilter` 等概念。 | 模板元编程 |
| I-TPL-07 | `if constexpr` 按类型或非类型模板参数选分支 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:134-153`、`177` | `if constexpr (ColumnLogicalType == LogicalType::kEmbedding) ... else { static_assert(false, "Unsupported column logical type"); }`；`if constexpr (WithLock && OwnMem) { lock = data_store_.SharedLock(c_idx); }`。 | 编译期分支 |
| I-TPL-08 | 非类型模板参数（布尔值和枚举值） | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:51`、`119-122` | `template <typename VecStoreType, typename LabelType, bool OwnMem>`；`template <bool WithLock, FilterConcept<LabelType> Filter = std::nullopt_t, LogicalType ColumnLogicalType = LogicalType::kEmbedding, ...>`。 | 模板 |
| I-TPL-09 | 类模板偏特化 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:495-496`、`576-577` | 主模板 `class KnnHnsw : public KnnHnswBase<VecStoreType, LabelType, OwnMem>`，另有 `class KnnHnsw<VecStoreType, LabelType, false>` 这个不拥有内存的偏特化版本。 | 模板 |
| I-TPL-10 | `std::conditional_t` 在编译期选类型 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:116`、`128-130`，`src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:48` | `using SIMDFuncType = std::conditional_t<std::is_same_v<DataType, float>, f32, i32> (*)(const DataType *, const DataType *, size_t);`，这里同时出现了函数指针类型的写法。 | 模板元编程 |
| I-TPL-11 | 模板模板参数 | `src/storage/knn_index/merge_knn.cppm:55`、`80` | `template <template <typename> typename ResultHandler, template <typename, typename> typename C, typename DistType, bool use_threshold>`。 | 模板 |
| I-TPL-12 | 调用依赖名的成员模板需要 `template` 关键字 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:125` | `res = index->template KnnSearch<Filter, WithLock>(reinterpret_cast<QueryVecType>(q), k, filter, option);`。 | 模板 |
| I-TPL-13 | 泛型 lambda 配合 `std::decay_t<decltype(x)>` 取实际类型 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:119-128` | `std::visit([&](auto &&index) { using T = std::decay_t<decltype(index)>; if constexpr (!std::is_same_v<T, std::nullptr_t>) { ... } }, hnsw_);`。 | 泛型 lambda |
| I-TPL-14 | 用 `std::variant` 装下所有模板实例来做类型擦除 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:39`，`src/storage/knn_index/sparse/bmp_handler.cppm:41` | `using AbstractHnsw = std::variant<std::unique_ptr<KnnHnsw<PlainCosVecStoreType<float>, SegmentOffset>>, ...>;`。这是工程里替代虚函数的主要手段。 | 类型擦除 |
| I-TPL-15 | 缩写函数模板（参数写 `auto`） | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:117` | `SearchIndex(const auto &q, size_t k, const Filter &filter, const KnnSearchOption &option = {}) const {` | C++20 |
| I-TPL-16 | `consteval` 函数与 `std::index_sequence` 展开 | `src/storage/fast_rough_filter/min_max_data_filter_impl.cpp:43` | `consteval auto GetVariantEmplaceFuncs(std::index_sequence<I...>)`，在编译期生成一张函数表。 | 编译期计算 |
| I-TPL-17 | 旧式检测惯用法 `std::void_t` 与 `std::enable_if` 仍有残留 | `src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:59`，`src/storage/invertedindex/common/external_sort_merger.cppm:157` | `struct has_compress_type<T, std::void_t<typename T::CompressType>> : std::true_type {};`。读者需要同时认得新旧两种约束写法。 | 模板元编程 |
| I-TPL-18 | 简单的单例类模板 | `src/common/singleton.cppm:19-28` | `inline static T &instance() { static T instance; return instance; }`，依赖局部静态变量的线程安全初始化。`InfinityContext::instance()` 就是这样来的。 | 设计模式 |
| I-TPL-19 | 用继承选择基类的模板技巧 | `src/unit_test/base_test.cppm:29-30` | `class BaseTestWithParam : public std::conditional_t<std::is_same_v<T, void>, ::testing::Test, ::testing::TestWithParam<T>>`。 | 模板元编程 |
| I-TPL-20 | `static_assert` 做编译期契约 | `src/parser/type/serialize.h:26-30`，`src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:467` | `concept POD = std::is_trivial_v<T> && std::is_standard_layout_v<T>;`；`static_assert(std::derived_from<BaseT, IVF_Parts_Storage>);`。 | 编译期检查 |

### 4.4 错误处理约定（I-ERR）

结论先行：工程同时使用两套机制。可预期的失败用返回值 `Status` 表达；需要中断当前查询时调用 `RecoverableError(status)` 抛出可恢复异常；发现内部不变量被破坏时调用 `UnrecoverableError(message)` 抛出不可恢复异常。查询入口统一捕获这两种异常。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-ERR-01 | `Status` 类与工厂函数 | `src/common/status.cppm:224-271` | `static Status OK() { return {}; }`，其余每种错误一个静态工厂函数，共 176 个 `static Status` 声明。调用方写 `if (!status.ok()) { ... }`。 | 错误处理 |
| I-ERR-02 | `Status` 只能移动，复制要显式调用 `clone()` | `src/common/utility/exception.cppm:39`、`42` | 构造函数里 `status_(std::move(status))`，拷贝构造函数里 `status_(other.status_.clone())`。 | 移动语义 |
| I-ERR-03 | 两个异常类都继承 `std::exception` | `src/common/utility/exception.cppm:37`、`52` | `class RecoverableException : public std::exception`，`class UnrecoverableException : public std::exception`，都重写 `what() const noexcept`。 | 异常 |
| I-ERR-04 | 抛出动作封装在两个自由函数里 | `src/common/utility/exception_impl.cpp:55-61`、`71-89` | `RecoverableError` 先把文件名和行号追加到消息里，记一条错误日志，再 `throw RecoverableException(status)`。`UnrecoverableError` 会先打印事务历史和调用栈，刷新日志，再抛出。 | 异常 |
| I-ERR-05 | `Status` 转异常的固定写法 | `src/main/query_context_impl.cpp:218-222` | `auto status = logical_planner_->Build(...); if (!status.ok()) { RecoverableError(status); }`。 | 错误处理 |
| I-ERR-06 | 查询入口的统一捕获与回滚 | `src/main/query_context_impl.cpp:186`、`269`、`289`、`302` | `try { BeginTxn ... CommitTxn } catch (RecoverableException &e) { ... RollbackTxn ... } catch (UnrecoverableException &e) { ... }`。 | 异常 |
| I-ERR-07 | 事务冲突时整条语句自动重试 | `src/main/query_context_impl.cpp:118-120` | `do { query_result = QueryStatementInternal(base_statement); } while (!query_result.status_.ok() && query_result.status_.code_ == ErrorCode::kTxnConflict);`。 | 错误处理 |
| I-ERR-08 | 错误码要与 Python SDK 保持同步 | `src/common/status.cppm:22` | 注释 `// If new error codes are added, it also needs to be added to python/infinity/errors.py.`。 | 工程约定 |
| I-ERR-09 | 用 `DeferFn` 在作用域结束时执行清理 | `src/common/utility/defer_op.cppm:23-39` | 类模板 `DeferFn<FN>` 把可调用对象存在 `std::optional<FN>` 里，析构函数里调用它。拷贝被 `= delete` 禁用。这是 RAII（资源获取即初始化，即把清理动作绑定到对象生命周期）的直接应用。 | RAII |
| I-ERR-10 | 日志函数与级别判断 | `src/main/logger.cppm:46-79` | `LOG_TRACE`、`LOG_DEBUG`、`LOG_INFO`、`LOG_WARN`、`LOG_ERROR`、`LOG_CRITICAL` 都接受 `const std::string &`，通常与 `fmt::format` 搭配。`SHOULD_LOG_TRACE()` 用来避免在关闭的级别上做无谓的格式化。 | 日志 |

### 4.5 内存管理（I-MEM）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-MEM-01 | 所有权约定：共享对象用 `std::shared_ptr`，独占对象用 `std::unique_ptr`，不转移所有权时传裸指针或引用 | `src/main/query_context_impl.cpp:177-180`、`246-250` | `std::vector<std::unique_ptr<PhysicalOperator>> physical_plans`，传给片段构建器时取 `physical_plan.get()` 放进 `std::vector<PhysicalOperator *>`。 | 所有权 |
| I-MEM-02 | 语法树节点使用裸指针，需要手工管理 | `src/parser/parser.y:3064`，`src/main/infinity_impl.cpp:902` | `infinity::KnnExpr* match_vector_expr = new infinity::KnnExpr();`；接口签名 `std::vector<InsertRowExpr *> *&insert_rows`。 | 所有权 |
| I-MEM-03 | 在一块预先分配的内存上用定位 new 构造对象 | `src/common/memory/memory_chunk_impl.cpp:33`，`src/common/memory/byte_slice_impl.cpp:11` | `next_chunk = new (allocated_chunk) ChainedMemoryChunk(alloc_size);`。对象头和数据区连续存放。 | 内存布局 |
| I-MEM-04 | 块链式分配器 | `src/common/memory/memory_chunk.cppm:50-110` | `ChainedMemoryChunk` 用 `next_`、`prev_` 组成双向链表，`ChunkAllocator` 记录 `used_bytes_` 和 `total_bytes_`。倒排索引的内存结构建立在它上面。 | 内存池 |
| I-MEM-05 | 对齐分配与栈上对齐 | `src/storage/invertedindex/search/batch_or_iterator_impl.cpp:84`，`src/common/simd/hnsw_simd_func.cppm:102` | `aligned_buffer_ = std::aligned_alloc(64, alloc_bytes);`；`alignas(64) float MulTmpRes[8];`。SIMD 的对齐加载指令要求地址按 32 或 64 字节对齐。 | 对齐 |
| I-MEM-06 | 用 `std::variant` 表达「自己拥有内存」或「借用缓冲管理器的内存」 | `src/storage/column_vector/vector_buffer.cppm:107`，`src/storage/column_vector/var_buffer.cppm:71` | `std::variant<std::unique_ptr<char[]>, BufferHandle> ptr_;`。 | 所有权 |
| I-MEM-07 | 内存映射文件 | `src/storage/io/virtual_store_impl.cpp:418-422`、`514`、`527` | `mmap(NULL, len_f, PROT_READ, MAP_SHARED, f, 0)`，随后 `madvise`，释放时 `munmap`。映射偏移必须按页对齐，所以有 `align_offset` 和 `align_length`。 | 操作系统接口 |
| I-MEM-08 | 全局内存分配器替换为 jemalloc，并支持堆剖析 | `CMakeLists.txt:205-210`，`src/bin/infinity_main.cpp:175` | 非 Debug 构建静态链接 `libjemalloc_pic.a`；`mallctl("prof.dump", ...)` 触发堆快照。 | 内存分配器 |
| I-MEM-09 | 预取指令 | `src/common/simd/simd_common_tools.cppm:33`，`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:184-185` | `__builtin_prefetch(addr, 0, hint);`；图搜索时提前预取若干个邻居的向量，步长由 `L1_CACHE_SIZE / 向量字节数` 决定（第 76 行）。需要理解 CPU 缓存层级。 | 性能 |
| I-MEM-10 | 调试期对象计数 | `src/common/blocking_queue.cppm:31-33` | `#ifdef INFINITY_DEBUG GlobalResourceUsage::IncrObjectCount(...) #endif`，用来在测试里发现对象泄漏。 | 调试手段 |

### 4.6 并发（I-CON）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-CON-01 | 互斥锁加两个条件变量实现有界阻塞队列 | `src/common/blocking_queue.cppm:43-55`、`105-113`、`143-152` | 入队时 `full_cv_.wait(lock, [this] { return queue_.size() < capacity_; });`，出队时 `empty_cv_.wait(lock, [this] { return !queue_.empty(); });`。`DequeueBulk` 用 `swap` 一次取走整批，这是调度器和预写日志线程的基础设施。项目没有使用第三方无锁队列。 | 并发 |
| I-CON-02 | 条件变量等待必须带谓词 | `src/storage/new_txn/new_txn_impl.cpp:2138-2139`、`4618-4620` | 提交线程 `commit_cv_.wait(lk, [this] { return commit_bottom_done_; });`，后台线程置位后 `commit_cv_.notify_one();`。 | 并发 |
| I-CON-03 | 读写锁 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:176-178`、`391` | 搜索时 `std::shared_lock<std::shared_mutex> lock;`，插入时 `std::unique_lock<std::shared_mutex> lock = data_store_.UniqueLock(vertex_i);`。锁的粒度是每个顶点。 | 并发 |
| I-CON-04 | 原子变量的比较并交换做状态机切换 | `src/network/thrift_server_impl.cpp:122`，`src/storage/wal/wal_manager_impl.cpp:76` | `if (auto expect = ThriftServerStatus::kStopped; !status_.compare_exchange_strong(expect, ThriftServerStatus::kRunning))`。 | 原子操作 |
| I-CON-05 | 原子变量的 `wait` 接口 | `src/network/pg_server_impl.cpp:80` | `status_.wait(PGServerStatus::kStopping);`，这是 C++20 的原子等待。 | 原子操作 |
| I-CON-06 | 显式内存序 | `src/common/utility/spinlock.cppm:229`，`src/storage/knn_index/emvb/emvb_index_in_mem.cppm:81`，`src/storage/common/rcu_multimap.cppm:847` | `bits_.compare_exchange_strong(expect, WRITER, std::memory_order::acq_rel);`；`is_built_.test(std::memory_order_acquire)`。全工程只有 18 个文件显式写内存序，其余都用默认的顺序一致。 | 原子操作 |
| I-CON-07 | `std::atomic_flag` 当一次性开关 | `src/planner/optimizer/index_scan/index_filter_evaluators.cppm:95`，`src/planner/optimizer/index_scan/index_filter_evaluators_impl.cpp:573` | `std::atomic_flag after_optimize_ = {};`，`after_optimize_.test_and_set(std::memory_order_release);`。 | 原子操作 |
| I-CON-08 | 读写自旋锁（移植自 folly） | `src/common/utility/spinlock.cppm:161-252` | `class SpinLock` 用一个原子整数的位表示读者计数和写者标志。文件开头的长注释明确建议优先用互斥锁。 | 并发 |
| I-CON-09 | 读多写少的 RCU 风格多重映射 | `src/storage/common/rcu_multimap.cppm:12`、`624`、`847` | `mutable std::atomic<u64> rcu_reader_count_{0};`，写者等读者计数归零后再回收旧版本。 | 并发 |
| I-CON-10 | `thread_local` | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:108`，`src/storage/knn_index/sparse/bp_reordering.cppm:72` | `static thread_local std::mt19937 generator;`，每个线程一个随机数引擎，避免加锁。 | 并发 |
| I-CON-11 | 二元信号量做异步完成通知 | `src/storage/new_txn/new_txn.cppm:772`，`src/storage/new_txn/new_txn_index_impl.cpp:908` | `std::unique_ptr<std::binary_semaphore> sema = memory_indexer->AsyncInsert(col_ptr, offset, row_cnt);`。 | 并发 |
| I-CON-12 | 第三方线程池 ctpl 与 `std::future` | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:152`、`168-173` | `auto &thread_pool = InfinityContext::instance().GetHnswBuildThreadPool();`，`futs.emplace_back(thread_pool.push([&index, i1, i2](int id) { ... }));`。 | 线程池 |
| I-CON-13 | 直接创建 `std::thread` 的后台线程 | `src/storage/wal/wal_manager_impl.cpp:91`，`src/network/pg_server_impl.cpp:53`、`91` | `new_flush_thread_ = std::thread([this] { NewFlush(); });`。PG 服务端为每个连接起一个线程。 | 线程 |
| I-CON-14 | 线程绑核 | `src/storage/invertedindex/common/external_sort_merger_impl.cpp:357-363` | `pthread_setaffinity_np(thread->native_handle(), sizeof(cpu_set_t), &cpuset);`。 | 操作系统接口 |
| I-CON-15 | `volatile` 成员在并发读写结构里的使用 | `src/storage/invertedindex/format/posting_buffer.cppm:20-26` | `u8 *volatile memory_buffer_;`。读者需要知道 `volatile` 不提供原子性，这段代码依赖单写者多读者的约定。 | 并发 |
| I-CON-16 | 无参数模板推导的 `std::lock_guard` | `src/storage/new_txn/new_txn_manager_impl.cpp:297` | `std::lock_guard guard(locker_);`，类模板实参推导省去了尖括号。 | 并发 |

### 4.7 SIMD 与位运算（I-SIMD）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-SIMD-01 | 运行时检测 CPU 能力并返回函数指针 | `src/common/simd/simd_init_h.h:23-26`，`src/common/simd/simd_init_impl.cpp:80-90` | 依次判断 `IsAVX512Supported()`、`IsAVX2Supported()`、`IsSSE2Supported()`，返回对应实现的函数指针，否则返回标量版本。 | SIMD |
| I-SIMD-02 | 函数指针表在首次使用时初始化 | `src/common/simd/simd_functions.cppm:29`、`79` | `F32DistanceFuncType HNSW_F32L2_ptr_ = Get_HNSW_F32L2_ptr();`，`export const SIMD_FUNCTIONS &GetSIMD_FUNCTIONS()`。 | SIMD |
| I-SIMD-03 | 编译期宏决定某个实现是否被编译 | `src/common/simd/hnsw_simd_func.cppm:55`、`99`、`157` | `#if defined(__AVX512F__)`、`#if defined(__AVX2__)`、`#if defined(__SSE2__)`。因此实际能分发到哪个版本，同时取决于编译时的 `-march` 和运行时的 CPU。 | SIMD |
| I-SIMD-04 | 距离策略类在构造时按维度选函数 | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:63-90` | 维度能被 16 整除时用 `HNSW_F32L2_16_ptr_`，否则用带尾部处理的 `HNSW_F32L2_ptr_`；`i8` 和 `u8` 还分 64、32、16 三档。 | SIMD |
| I-SIMD-05 | ARM 平台通过 SIMDe 复用同一套内建函数 | `CMakeLists.txt:86-89`，`src/common/simd/diskann_simd_func.cppm:27` | `-DSIMDE_ENABLE_NATIVE_ALIASES`。源码里没有手写的 NEON 内建函数（`vld1q` 等模式匹配数为 0）。 | 跨平台 |
| I-SIMD-06 | 编译器位操作内建函数 | `src/common/utility/builtin.h:56-61`，`src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:108`，`src/common/simd/distance_simd_functions_impl.cpp:84` | `__builtin_clz` 求最高位，`__builtin_ctzll(chunk_size)` 把除法变成移位，`__builtin_popcount(xor_result)` 算汉明距离。 | 位运算 |
| I-SIMD-07 | 用移位和掩码把段号与段内偏移拼成一个行号 | `src/common/default_values.cppm:51-52`、`71-72` | `BLOCK_OFFSET_SHIFT = 13`、`BLOCK_OFFSET_MASK = 0x1FFF`、`SEGMENT_OFFSET_IN_DOCID = 23`、`SEGMENT_MASK_IN_DOCID = 0x7FFFFF`。这些常量必须和块容量 8192、段容量 8388608 同步修改。 | 位运算 |

## 5. 各子模块的职责、关键类与阅读范围

这一节按子模块说明职责、关键类、关键数据结构，以及读懂它需要的 C++ 知识和数据库知识。带证据的知识点表统一放在第 6 节。

### 5.1 公共层 `src/common` 与模块入口 `src/bin`

公共层的职责是提供全工程共用的基础设施，包括类型别名、默认常量、状态码与异常、第三方库的模块封装、阻塞队列、内存块、SIMD 函数和分词器。关键类与文件已经在第 3 节和第 4 节给出证据，这里只列阅读范围。

- 通读的文件有 `infinity_type.cppm`、`singleton.cppm`、`blocking_queue.cppm`（前 160 行）、`utility/exception.cppm`、`utility/exception_impl.cpp`、`utility/defer_op.cppm`、`boost.cppm`、`memory/memory_chunk.cppm`、`src/bin/infinity.cppm`、`src/bin/compilation_config.cppm.in`。
- 抽样的文件有 `status.cppm`（第 15 到 60 行和第 224 到 271 行）、`default_values.cppm`（第 15 到 83 行）、`third_party.cppm`（第 15 到 200 行）、`utility/spinlock.cppm`（文件头注释和 `SpinLock` 类）、`src/bin/infinity_core.cppm`（前 60 行）。
- `src/common/simd` 和 `src/common/analyzer` 的阅读范围见第 5.5 节。
- 没有读的文件有 `toml.cppm`、`zsv.cppm`、`parallel_hashmap.cppm`、`utility/radix_sort.*`、`utility/random*`、`utility/smallfloat.cppm`、`utility/sparse_gram.h`。

### 5.2 查询层：`src/parser`、`src/planner`、`src/expression`、`src/function`

本节各小节里的文件名都相对于对应的子目录。

#### 5.2.1 `src/parser`（词法、语法、AST、类型系统）

- **职责**：把 SQL 文本变成抽象语法树（AST，即语句和表达式的树形内存表示），并定义全库共用的类型系统。
- **三套解析器**：
  - 主 SQL：`parser.y` 加 `lexer.l`，C 接口的可重入（reentrant，不使用全局变量、可多线程并发）纯解析器，符号前缀为 `sql`。
  - 独立表达式：`expression_parser.y` 加 `expression_lexer.l`，前缀为 `expression`，结构同上。
  - 全文检索查询串：`search_parser.y` 加 `search_lexer.l`，使用 bison 的 C++ 骨架 `lalr1.cc` 和 variant 语义值，扫描器是继承 `yyFlexLexer` 的 C++ 类。
- **生成机制**：`generate_parser.sh` 手工调用 flex 和 bison，生成的 `parser.cpp`、`lexer.cpp` 等直接提交在仓库里。
- **对外接口**：`SQLParser::Parse(sql_text, ParserResult*)`，内部依次调用 `sqllex_init`、`sql_scan_string`、`sqlparse`、`sql_delete_buffer`。
- **关键类**：
  - 语句：`BaseStatement` 及 18 个语句子类，由 `StatementType` 枚举区分。
  - 表达式：`ParsedExpr` 及子类 `ConstantExpr`、`ColumnExpr`、`FunctionExpr`、`KnnExpr`、`MatchExpr`、`MatchTensorExpr`、`MatchSparseExpr`、`FusionExpr`、`SearchExpr`、`SubqueryExpr` 等。
  - 类型：`DataType` 由 `LogicalType` 枚举加可选的 `TypeInfo` 组成；`ColumnDef` 描述列定义。
- **内存所有权**：混合风格。
  - 语句层几乎全是裸指针加手写析构，例如 `SelectStatement` 的十几个指针成员逐个 `delete`。
  - 较新的表达式节点（MATCH TENSOR、MATCH SPARSE、过滤条件）用 `std::unique_ptr`。
  - 词法器用 `strdup`/`malloc` 产生 C 字符串，语法动作里手工 `free`。
  - 语法出错时靠 `%destructor` 回收栈上的半成品。
- **错误处理**：三个 `.y` 文件里都没有使用 bison 的 `error` 记号做错误恢复，只用 `YYERROR`/`YYABORT` 加 `yyerror` 把消息写入结果对象。
- **所需 C++ 知识**：C 风格内存管理、虚析构、`dynamic_cast`、位域、匿名 union、`#pragma pack`、模板全特化、头文件外包一层命名模块（`export using`）。
- **所需数据库知识**：LALR(1) 文法、运算符优先级与结合性、词法起始条件、SQL 语句分类、向量/张量/稀疏向量/全文检索的查询语法。
- **通读**：`generate_parser.sh`、`sql_parser.cpp/.h/.cppm`、`lexer.l`、`search_parser.y`、`search_lexer.l`、`base_statement.h`、`parser_result.h`、`parsed_expr.h`、`knn_expr.h`、`match_expr.h`、`fusion_expr.h`、`match_tensor_expr.h`、`match_sparse_expr.h`、`search_expr.h`、`constant_expr.h`、`select_statement.h`、`logical_type.h`、`varchar.h`、`tensor_type.h`、`embedding_info.h`。
- **抽样**：
  - `parser.y`：1–560、818–840、921–1038、1491–1580、2980–3110、3373–3470、3746–3790、3850–3930、4440–4487。
  - `expression_parser.y`：55–70、495–510。
  - `data_type.h` 25–330；`type_info.h` 20–70；`internal_types.h` 20–124；`embedding_type.h` 25–140；`sparse_type.h` 20–80。
  - `column_def.h` 28–140；`select_statement.cpp` 20–100；`knn_expr.cpp` 22–60。
  - `row_id.h`、`float16.h`、`serialize.h`、`mixed_type.h` 各读了几十行。
- **未读**：
  - 机器生成文件 `parser.cpp/.h`、`lexer.cpp/.h`、`search_parser.*`、`expression_parser.*`、`search_lexer.cpp`、`FlexLexer.h`、`location.hh`。
  - `expression_lexer.l` 只看了 `%option` 行。
  - `statement/` 下其余语句、`table_reference/`、`stats/`、`type/datetime`、`type/geo`、`type/heterogenous`（除 `mixed_type.h`）、`type/info`（除 `embedding_info.h`）、`statement/extra/`。

#### 5.2.2 `src/planner`（绑定、逻辑计划、子查询、优化器）

- **职责**：把 AST 绑定（bind，即把名字解析为具体的表、列和函数）成带类型的表达式，再生成逻辑计划树并做规则优化。
- **主流程**：`LogicalPlanner::Build` 按 `StatementType` 分派。
  - SELECT、UPDATE、DELETE：先由 `QueryBinder` 产出 `BoundSelectStatement` 等绑定语句，再由 `BuildPlan` 生成 `LogicalNode` 树。
  - INSERT、DDL、SHOW 等：在 planner 里直接造节点。
- **名字解析**：
  - `BindContext` 保存当前查询块可见的表绑定（`binding_by_name_`）、CTE、选择列表别名，以及 group、aggregate、project 各阶段的表达式和虚拟表号。
  - `parent_` 指针串起外层查询；在当前层找不到列就递归到父层并把 `depth` 加一，`depth > 0` 即关联列。
  - `ExpressionBinder` 是基类，`WhereBinder`、`GroupBinder`、`HavingBinder`、`ProjectBinder`、`OrderBinder`、`LimitBinder`、`JoinBinder`、`InsertBinder`、`AggregateBinder` 覆写虚函数，实现各子句不同的绑定规则。
- **逻辑节点**：`LogicalNode` 是二叉树，带左右子节点和 `LogicalNodeType`。搜索相关节点有 `LogicalKnnScan`、`LogicalMatch`、`LogicalMatchTensorScan`、`LogicalMatchSparseScan`、`LogicalFusion`。
- **子查询**：`SubqueryUnnest` 区分非关联与关联子查询；关联的由 `DependentJoinFlattener` 把依赖连接下推，最终改写成 mark join 或 inner join。
- **优化器**：`Optimizer` 按固定顺序跑 5 到 6 条 `OptimizerRule`：
  1. `ApplyFastRoughFilter`：从过滤条件生成 min-max/布隆粗过滤器，挂到扫描节点上。
  2. `IndexScanBuilder`：把可用二级索引或全文索引的谓词下推，用 `LogicalIndexScan` 替换 `LogicalTableScan`；剩余谓词留在 Filter，没有剩余时删掉 Filter。同时包含正则到全文索引的改写。
  3. `ColumnPruner`：列裁剪，删除未被引用的投影和聚合表达式。
  4. `LazyLoad`：收集各节点实际需要的列，记成 `LoadMeta`，让扫描只读必要的列、其余延迟加载。
  5. `ColumnRemapper`：把按（表号，列号）寻址的 `ColumnExpression` 换成按位置寻址的 `ReferenceExpression`。
  6. `ResultCacheGetter`：仅在开启结果缓存时注册，命中后把节点换成 `LogicalReadCache`。
- **没有的东西**：没有独立的谓词下推规则，也没有常量折叠规则。源码里只有一句注释说表达式折叠应在逻辑计划阶段完成，在 planner 目录内没有找到对应实现。
- **所需 C++ 知识**：`shared_ptr`/`unique_ptr` 混用、虚函数与访问者模式、`static_pointer_cast`、`reinterpret_cast` 强转、三路比较加 `std::hash` 特化、`std::function` 递归 lambda、结构化绑定、带初始化的 if 和范围 for。
- **所需数据库知识**：SELECT 各子句的逻辑执行顺序、关联子查询去关联、mark join、列绑定与列重映射、两阶段聚合。
- **通读**：`optimizer_impl.cpp`、`optimizer_rule.cppm`、`logical_planner.cppm`、`logical_node.cppm`、`logical_node_type.cppm`、`column_binding.cppm`、`load_meta.cppm`、`apply_fast_rough_filter_impl.cpp`、`where_binder_impl.cpp`、`bind_alias_proxy_impl.cpp`、`logical_match_scan_base.cppm`。
- **抽样**：
  - `logical_planner_impl.cpp`：130–520、2288–2325。
  - `query_binder_impl.cpp`：105–330。
  - `expression_binder_impl.cpp`：93–260、435–560、1172–1210、1284–1300；`expression_binder.cppm` 30–104。
  - `bind_context.cppm` 40–234；`bind_context_impl.cpp` 300–448；`binding.cppm` 30–82。
  - `bound_select_statement_impl.cpp`：105–135，另加节点构造行的检索。
  - `subquery_unnest_impl.cpp`：55–140、330–400；`dependent_join_flattener_impl.cpp` 50–120。
  - `column_pruner_impl.cpp` 40–110；`lazy_load_impl.cpp` 40–130；`lazy_load.cppm` 28–94；`column_remapper_impl.cpp` 35–110。
  - `index_scan_builder_impl.cpp` 50–194；`result_cache_getter_impl.cpp` 35–130。
  - `logical_node_visitor.cppm` 25–73；`cached_node_base.cppm` 25–44。
- **未读**：`explain_ast_impl.cpp`、`explain_logical_plan_impl.cpp`、`optimizer/index_scan/` 下全部实现（只看了导出声明）、`regex_index_rewrite_impl.cpp`、`node/` 下绝大多数节点、其余 binder、`bound_delete/update/insert/compact_statement`、`bound/`、`cached_node/` 其余文件、`correlated_expressions_detector`、`rewrite_correlated_expressions`、`logical_node_visitor_impl.cpp`。

#### 5.2.3 `src/expression`（绑定后的表达式）

- **职责**：定义绑定后带类型的表达式树，是 planner 和执行器之间的公共数据结构。
- **关键类**：`BaseExpression` 继承 `enable_shared_from_this`，持有 `ExpressionType` 和子表达式数组，纯虚函数 `Type()` 返回 `DataType`。19 个子类：
  - 列与引用：`ColumnExpression`、`ReferenceExpression`。
  - 计算：`ValueExpression`、`FunctionExpression`、`AggregateExpression`、`CastExpression`、`CaseExpression`、`InExpression`、`BetweenExpression`、`ConjunctionExpression`。
  - 搜索：`SubqueryExpression`、`KnnExpression`、`MatchExpression`、`MatchTensorExpression`、`MatchSparseExpression`、`FusionExpression`、`SearchExpression`、`FilterFulltextExpression`、`UnnestExpression`。
- **工具函数**：`expression_transformer` 提供按 AND 拆分与合并，以及广度优先遍历。
- **所需知识**：多态类层次、`Hash`/`Eq` 虚函数（供结果缓存使用）、const 成员加默认成员初始化、合取范式拆分。
- **通读**：`reference_expression.cppm`、`search_expression.cppm`、`fusion_expression.cppm`、`subquery_expression.cppm`、`expression_transformer.cppm`。
- **抽样**：`expression_type.cppm` 20–80（其余靠检索）、`base_expression.cppm` 28–96、`column_expression.cppm` 28–102、`knn_expression.cppm` 30–78、`function_expression.cppm` 28–50、`aggregate_expression.cppm` 28–48、`match_tensor_expression.cppm` 30–64、`expression_transformer_impl.cpp` 28–110。
- **未读**：所有其他 `*_impl.cpp`，以及 value、cast、case、in、between、conjunction、match、match_sparse、filter_fulltext、unnest、correlated_column 的接口文件。

#### 5.2.4 `src/function`（标量、聚合、类型转换、特殊函数）

- **职责**：内置函数的注册、重载决议和向量化执行框架。
- **注册**：`BuiltinFunctions::Init` 依次注册聚合、标量、表函数（当前为空实现）、特殊函数。每个函数名对应一个 `FunctionSet`（同名重载集合），通过 `NewCatalog::AddFunctionSet` 存入目录。
- **重载决议**：`ScalarFunctionSet::GetMostMatchFunction` 对每个候选累加各参数的隐式转换代价（查 `CastTable` 的二维代价矩阵，负数表示不可转换），取代价最小者；并列则报多重匹配错误。绑定器随后为类型不一致的实参插入 `CastExpression`。
- **标量执行**：
  - 没有使用 concept。
  - 每个函数是一个带模板静态方法 `Run` 的空结构体，对每种类型组合写全特化。
  - `ScalarFunction::BinaryFunction<L,R,O,Op>` 这类静态模板被实例化后取地址，作为普通函数指针存入 `ScalarFunction`。
  - 中间用 `BinaryOpDirectWrapper`、`BinaryTryOpWrapper` 等包装器决定失败时是否把结果置空。
- **聚合**：状态对象（如 `SumState<In,Out>` 的各特化）提供 `Initialize`/`Update`/`Finalize`/`Size`。`UnaryAggregate` 模板把它们包成三个 `std::function`，状态内存是 `char[]`。框架内用 `if constexpr (requires {...})` 探测状态类是否有某个静态成员。
- **类型转换**：`CastFunction::GetBoundFunc` 按源类型分派到 `BindIntegerCast<T>` 等，再按目标类型返回 `BoundCastFunc`（函数指针包装）。embedding、tensor、sparse 的元素类型组合用变参模板加 `if constexpr` 展开。
- **所需知识**：模板全特化、依赖名处的 `template` 消歧、函数指针与模板实例取地址、`__builtin_add_overflow`、变参模板、`__VA_OPT__` 递归宏、CRTP 单例、列式向量与空值位图。
- **通读**：`function.cppm`、`function_set.cppm`、`special_function.cppm`、`cast/bound_cast_func.cppm`、`cast/cast_table.cppm`。
- **抽样**：
  - `scalar_function.cppm`：30–140、300–365、438–456、640–673。
  - `scalar/add_impl.cpp`：30–130、255–360。
  - `scalar_function_set_impl.cpp` 30–140；`aggregate_function_set_impl.cpp` 30–90；`aggregate_function.cppm` 28–167。
  - `aggregate/sum_impl.cpp`：28–110、215–250。
  - `builtin_functions_impl.cpp` 95–250；`cast/cast_table_impl.cpp` 28–80；`cast/cast_function_impl.cpp` 50–156。
  - `cast/integer_cast.cppm` 40–110；`cast/float_cast.cppm` 276–310；`cast/embedding_cast.cppm` 290–310；`cast/column_vector_cast.cppm` 30–90。
- **未读**：`scalar/` 下其余约 120 个文件、`aggregate/` 的 avg、count、first、max、min（仅检索命中若干行）、`table/`、`table_function.cppm`、`function_data.cppm`、其余 `cast/*.cppm`。


### 5.3 执行层、调度层、进程入口与网络层

**`src/executor`（执行层）。** 它的职责是把逻辑计划变成物理算子树，再切成计划片段，并实现各个算子。

- 关键类有六个。`PhysicalPlanner` 按逻辑节点类型分派到各个 `BuildXxx` 函数。`PhysicalOperator` 是算子基类，左右孩子用 `std::unique_ptr` 持有。`OperatorState` 是每个任务、每个算子各一份的运行状态，输出数据块放在 `data_block_array_`，通过 `prev_op_state_` 指针读上游输出。`PhysicalSource` 和 `PhysicalSink` 是每个片段首尾的数据入口和出口。`PlanFragment` 持有算子指针数组，执行时倒序遍历。`ExpressionEvaluator` 按表达式类型分派，对整列向量求值。
- 片段的切分规则是：遇到合并类算子（MergeKnn、MergeTop、MergeLimit、MergeAggregate 等）和融合算子 Fusion 时新开子片段，父片段的数据源设为本地队列，子片段的汇也设为本地队列。是否需要合并算子，由物理计划器按 `TaskletCount()`（可以并行的小任务数）决定。
- 有三处实现现状需要读者知道。哈希连接 `PhysicalHashJoin::Execute` 是空壳，直接返回 true；物理计划器把连接生成为嵌套循环连接；片段构建器对所有连接和集合运算直接报「Not support」。`executor/` 下没有独立的哈希表文件，分组用的哈希表是 `aggregate_utils.cppm` 里的 `FlatHashMap` 别名。
- 需要的 C++ 知识是虚函数与 `final`、`std::unique_ptr` 的所有权转移、`static_cast` 向下转型、模板模板参数、`enum class` 配合 `switch`。需要的数据库知识是拉取式执行模型与推送式执行模型的区别、向量化执行、前 K 个结果的堆合并、倒数排名融合、BM25 全文打分、多版本并发控制下的行可见性。
- 通读的文件有 `physical_operator.cppm`、`fragment_builder_impl.cpp`、`fragment/plan_fragment.cppm`、`fragment/plan_fragment_impl.cpp`、`aggregate_utils.cppm`、`operator/physical_source_impl.cpp`、`operator/physical_filter_impl.cpp`、`operator/physical_hash_join_impl.cpp`、`operator/physical_scan/physical_merge_knn_impl.cpp`、`operator/physical_scan/physical_table_scan_impl.cpp`（第 48 行起）。
- 抽样的文件有 `operator_state.cppm`（20-184、440-624）、`operator_state_impl.cpp`（30-140）、`physical_planner_impl.cpp`（153-180、345-368、627-658、697-723、772-870、1066-1117）、`operator/physical_sink_impl.cpp`（40-110、446-514）、`operator/physical_insert_impl.cpp`（45-200、225-284）、`operator/physical_fusion_impl.cpp`（84-135、494-540）、`operator/physical_match_impl.cpp`（236-300、352-370）、`operator/physical_scan/physical_knn_scan_impl.cpp`（245-283、509-545，另由主审读了 845-979）、`expression/expression_evaluator_impl.cpp`（47-95）。
- 只看了函数清单或声明的文件有 `physical_aggregate_impl.cpp`、`physical_sink.cppm`、`physical_source.cppm`、`physical_operator_type.cppm`、`explain_fragment_impl.cpp`、`explain_physical_plan_impl.cpp`。
- 没有读的部分是其余约 50 个算子、`physical_show/`、`physical_check/`、`snapshot/`、`expression_selector`、`expression_state`。

**`src/scheduler`（调度层）。** 它的职责是为每个片段生成任务，分发给工作线程，并把结果交回发起查询的线程。

- 关键类有五个。`TaskScheduler` 的工作线程数取 CPU 核数与配置上限里较小的一个，每个工作线程有一个专属的 `BlockingQueue<FragmentTask *>`，并且绑定到固定的核。`FragmentContext` 有三个子类，对应串行物化、并行物化、并行流式三种片段类型。`FragmentTask` 的状态有等待、运行、完成、出错四种。`Notifier` 用互斥锁和条件变量让发起线程等到全部任务结束。`FragmentData`、`FragmentError`、`FragmentNone` 是片段之间经队列传递的消息。
- 调度流程是：`BuildTask` 递归建立任务并把相邻算子的状态串起来；`Schedule` 先投递叶子片段，按最小负载选工作线程；子片段全部完成后由 `TryFinishFragment` 调度父片段，流式片段只要已经发出数据就提前调度父片段；暂时没有输入的任务用 `QuitFromWorkerLoop` 退回等待状态。
- 调度器的任务队列是加锁的有界阻塞队列，不是无锁队列，也没有自旋等待。这部分代码里的原子操作全部使用默认的顺序一致内存序。
- 通读的文件有 `task_scheduler.cppm`、`task_scheduler_impl.cpp`、`fragment_task.cppm`、`fragment_task_impl.cpp`、`fragment_data.cppm`、`fragment_context.cppm`。抽样的文件是 `fragment_context_impl.cpp`（70-77、236-262、400-640、721-760、957-1010、1210-1330）。没有读 `task_result.*`。

**`src/main` 与 `src/bin`（进程级上下文与入口）。** 它们的职责是进程级上下文、一次查询的全流程、会话、配置、日志和集群管理。

- 关键类有八个。`InfinityContext` 是单例，分 `InitPhase1` 和 `InitPhase2` 两阶段启动，所有角色切换都走 `ChangeServerRole` 这个两层 `switch` 的状态机。`QueryContext::QueryStatementInternal` 依次完成开事务、逻辑计划、优化、物理计划、切片段、建任务、调度取结果、提交，出现异常时回滚。`Infinity` 是进程内接口类，Thrift 和 HTTP 层都调用它。`BaseSession` 持有当前事务。`Config` 用 toml++ 解析配置，每个读取函数都加互斥锁。`Logger` 封装 spdlog。`ClusterManager` 管理主节点、从节点、学习节点的注册、心跳和日志同步。`QueryProfiler` 和 `TaskProfiler` 分别按查询阶段和按算子计时。
- 进程入口 `infinity_main.cpp` 依次做这些事：用 CLI11 解析命令行，执行第一阶段初始化，启动 Thrift 与节点间服务、PG 线程、HTTP 线程和关停线程，注册信号处理函数，执行第二阶段初始化。收到信号后只设置标志并唤醒条件变量，由关停线程按 HTTP、PG、`InfinityContext::UnInit` 的顺序关闭。
- 通读的文件有 `infinity_main.cpp`、`infinity_context.cppm`、`infinity_context_impl.cpp`、`session.cppm`、`session_manager.cppm`、`logger.cppm`、`logger_impl.cpp`、`resource_manager.cppm`、`cluster_manager.cppm`。
- 抽样的文件有 `query_context_impl.cpp`（60-639，其中 520-560 未读）、`infinity_impl.cpp`（40-148 加函数清单）、`config_impl.cpp`（660-700 加 grep）、`options.cppm`（20-152）、`cluster_manager_leader_impl.cpp`（30-150、400-529）、`cluster_manager_reader_impl.cpp`（92-250、285-337）、`profiler.cppm`（180-216）、`profiler_impl.cpp`（213-264）、`variables.cppm`（22-72）、`variables_impl.cpp`（24-50）。
- 没有读的文件有 `cluster_manager_impl.cpp`、`cluster_manager_admin_impl.cpp`、`cluster_manager_standalone_impl.cpp`、`query_options.cppm`、`query_result_impl.cpp`、`options_impl.cpp`。

**`src/network`（网络层）。** 它提供三种对外协议和一种节点间协议。

- Thrift 服务默认使用 `PoolThriftServer`，也就是 `TThreadPoolServer` 加二进制协议加缓冲传输，每个连接占用线程池里的一个线程，并且新建一个 `InfinityThriftService` 作为请求处理对象。会话保存在一张静态的「会话号到 `std::shared_ptr<Infinity>`」映射里，用互斥锁保护。
- PostgreSQL 线协议只用 Boost.Asio 做异步接受连接，每个连接起一个分离的线程，之后用同步读写。`BufferReader` 和 `BufferWriter` 是 4096 字节的环形缓冲区，整数用 `ntohl`、`htonl` 转换网络字节序。协议只实现了简单查询消息 `'Q'`，认证恒成功，收到 SSL 请求时回 `'N'`。
- HTTP 服务基于 oatpp，但没有使用 oatpp 的 `ENDPOINT` 宏。实际做法是每个接口写一个 `HttpRequestHandler` 子类，再用 `router->route` 注册。`http/http_search` 负责把 JSON 请求解析成表达式。
- 节点间通信的 `PeerClient` 有一个后台线程，从阻塞队列取 `PeerTask`，再同步调用 Thrift；调用方用任务自带的条件变量等待完成。
- 集群功能处于半停用状态。`AdminExecutor::SetRole` 的函数体（`src/admin/admin_executor_impl.cpp` 第 4408 到 4579 行）全部被注释掉；从节点应用同步日志的 `ApplySyncedLogNolock` 和 `ContinueStartup` 的函数体也被注释掉，只剩 `FlushLogByReplication` 把日志落盘。
- 通读的文件有 `thrift_server.cppm`、`thrift_server_impl.cpp`、`pg_server_impl.cpp`、`pg_protocol_handler_impl.cpp`、`pg_message.cppm`。
- 抽样的文件有 `connection_impl.cpp`（40-250）、`infinity_thrift_service.cppm`（60-140）、`infinity_thrift_service_impl.cpp`（90-200、469-500、2989-3030）、`http_server_impl.cpp`（60-140、225-270、4246-4410）、`peer_task.cppm`（24-110）、`peer_thrift_client_impl.cpp`（30-200、432-454）、`peer_server_thrift_service_impl.cpp`（151-171）、`thrift/infinity.thrift`（363-376、629-652）、`thrift/peer_server.thrift`（1-30、72-78）。`buffer_reader*` 和 `buffer_writer*` 只做了 grep。
- 没有读的文件有 `ring_buffer_iterator.cppm`、`node_info*`、`peer_thrift_server_impl.cpp` 的主体、`http/http_search_impl.cpp`，以及生成代码本体。

**`src/admin`、`src/metrics` 与外围目录。** `AdminExecutor` 全部是静态函数，按 `AdminStmtType` 分派，在维护模式下直接读预写日志和元数据，只读了第 60 到 80 行、第 4408 到 4581 行和函数清单。`SystemInfo` 提供内存、CPU、打开文件数三个静态函数，只读了头文件和 grep 结果。`python/infinity_sdk` 的 `connect()` 返回 Thrift 连接，`infinity_http.py` 是用 `requests` 库写的 HTTP 客户端。Python 嵌入式绑定已经废弃：`src/embedded_infinity_ext.cpp.deprecate` 是基于 nanobind 的旧源码，`src/common/python.cppm` 的内容整体包在 `#if 0` 里。`client/cpp` 是基于生成的 `InfinityServiceClient` 的 C++ 客户端，`go/` 是同样走 Thrift 的 Go SDK。这三个外围目录都只看了目录列表和 grep 结果。

### 5.4 存储引擎核心 `src/storage`（不含各类索引的内部算法）

**顶层（`storage`、`data_block`、`result_cache_manager`）。** `Storage` 用 `std::unique_ptr` 持有全部子系统，并按存储模式（未初始化、管理、只读、可写）完成启动、角色切换和恢复。从管理模式切到可写模式（`AdminToWriter`）时的启动顺序是：缓冲管理器、键值存储与元数据目录、读取预写日志、事务管理器、日志管理器、重放日志、恢复内存索引、做一次检查点、启动各后台线程。需要的 C++ 知识是 `std::unique_ptr` 的所有权与析构顺序、结构化绑定、嵌套 `switch` 状态机和互斥锁；需要的数据库知识是主从角色，以及「先找到检查点再重放其后日志」的恢复模型。`storage_impl.cpp` 读了第 80 到 1005 行（第 701 到 799 行除外）；`storage.cppm`、`data_block.cppm`、`result_cache_manager.cppm` 只做了 grep；`data_block_impl.cpp`、`data_table*`、`base_table.cppm`、`view.cppm` 没有读。

**`catalog` 与 `catalog/meta`（元数据）。** 元数据全部存在 RocksDB 里，键是用竖线分隔的可读字符串。

- 关键类有这些。`KVStore`、`KVInstance`、`KVIterator` 是对 RocksDB 事务型数据库的封装。`KeyEncode` 负责键的编码。`DBMeta`、`TableMeta`、`SegmentMeta`、`BlockMeta`、`ColumnMeta` 是各层元数据的访问对象，构造时只持有编号，取数据时再查键值存储。`BlockVersion` 是块版本文件，承担行级可见性判断。`NewCatalog` 保存进程内的块锁表和内存索引表。`MetaCache` 是元数据的最近最少使用缓存。`SystemCache` 负责分配段号等编号。
- 需要的 C++ 知识是裸指针的 RAII 包装、继承第三方的监听器接口、`std::shared_mutex`、`std::lower_bound` 与 `std::upper_bound`、用 `std::list` 加哈希表实现最近最少使用缓存。需要的数据库知识是多版本并发控制、快照读、日志结构合并树键值库的前缀扫描与合并算子。
- `block_version.cppm` 和 `block_version_impl.cpp` 基本通读；`kv_store_impl.cpp` 读了第 30 到 551 行；`kv_code_impl.cpp` 把所有键格式串过了一遍。`column_meta_impl.cpp`、`block_meta_impl.cpp`、`segment_meta_impl.cpp`、`db_meta_impl.cpp`、`kv_utility_impl.cpp`、`meta_cache_impl.cpp`、`new_catalog.cppm`、`new_catalog_static_impl.cpp` 只按关键字抽样。`table_meta_impl.cpp`、`new_catalog_impl.cpp`、`meta_tree*`、`mem_index_impl.cpp`、`catalog_cache_impl.cpp`、`chunk_index_meta*`、`segment_index_meta*`、`table_index_meta*`、`meta_key*` 的正文没有读。`src/storage/meta/` 下的两个文件没有读。

**`new_txn`（事务）。** 关键类有四个：`NewTxnManager` 分配时间戳并维护几张按时间戳有序的 `std::map`；`NewTxn` 是单个事务；`BaseTxnStore` 的各子类记录本事务做了什么，用于冲突检测和生成日志；`TxnAllocator` 用单线程为追加、导入等事务分配段号和行号。

- 提交流程有九步：取提交时间戳；做冲突检测；按需走分配器；`PrepareCommit` 把元数据改动写进键值事务但不提交；送入日志队列；日志线程落盘；`BottomExecutor` 线程执行 `CommitBottom`，把数据写入块并更新版本；按时间戳顺序提交键值事务并唤醒前台线程；`PostCommit` 收尾。
- 需要的 C++ 知识是 `std::enable_shared_from_this`、条件变量、大量 `static_cast` 向下转型、同名函数按参数类型重载分派。需要的数据库知识是快照隔离、按事务类型划分的写写冲突矩阵、提交的内部两阶段流程。
- `new_txn_impl.cpp` 共 6224 行，读了 85-107、1739-1826、1981-2310、2909-3005、3102-3158、3347-3409、4560-4700、5180-5200 这些行段，其余只看了函数清单。`new_txn_manager_impl.cpp` 读了 101-160、228-240、286-320、416-508、759-888。`new_txn_data_impl.cpp` 读了 456-605、664-760、922-1058、1440-1527、1815-1937。`new_txn_index_impl.cpp` 只看了函数签名和调用链涉及的几行。`base_txn_store*`、`txn_allocator_impl.cpp` 只做了 grep。`new_txn_store*`、`txn_context*`、`txn_info.cppm` 没有读。

**`wal`（预写日志）。** 关键类是 `WalEntry`（继承 `WalEntryHeader`）、`WalCmd` 的多态层次、`WalManager`（只有一个刷盘线程 `NewFlush`）、`BottomExecutor` 和可以反向读取的 `WalEntryIterator`。有两个实现现状需要知道：仓库里没有 `catalog_delta` 文件，检查点是「一条日志命令加一次 RocksDB 刷写」；日志刷盘选项成员被标注为 `[[maybe_unused]]`，刷盘线程对每批事务固定执行一次 `fsync`。需要的 C++ 知识是手工二进制序列化、`reinterpret_cast`、CRC32、原子比较并交换；需要的数据库知识是组提交、日志切换与回收、按检查点截断重放。`wal_manager_impl.cpp` 读了 73-98、258-404、519-560、604-746；`wal_entry_impl.cpp` 读了 2169-2270；`bottom_executor_impl.cpp` 通读；`wal_entry.cppm` 读了枚举与头结构；`log_file_impl.cpp` 只做了 grep；各 `WalCmdXxx::WriteAdv` 的逐字段实现没有读。

**`buffer`（缓冲池）。** `BufferObj` 是缓冲对象，带状态（已加载、已卸载、已释放、干净、新建）和类型（持久、临时、暂存、待映射、已映射）。`BufferHandle` 是带引用计数的句柄。`LRUCache` 分成多个分片。`FileWorker` 是多态层次，子类有数据、变长、版本、原始文件，以及各种索引的文件读写器。需要的 C++ 知识是纯虚函数与模板方法模式、拷贝与移动的五个特殊成员函数、`std::defer_lock` 加 `try_lock`、原子计数；需要的数据库知识是钉住与解钉、淘汰、溢写到临时目录、只读内存映射。`buffer_handle_impl.cpp` 通读；`buffer_manager_impl.cpp` 读了 51-93、121-157、249-266、350-354；`buffer_obj_impl.cpp` 读了 70-215、232-330、395-440；`file_worker_impl.cpp` 读了 142-205；其余文件读写器的正文没有读。

**`persistence` 与 `io`（持久化与文件访问）。** `PersistenceManager` 把小文件按 8 字节对齐追加到「当前对象」里，文件路径到对象地址（对象键、偏移、大小）的映射写进 RocksDB，对象带引用计数。`VirtualStore` 是静态工具类，本地文件用 POSIX 调用，远端通过 `S3ClientMinio` 访问。`ObjectStorageProcess` 是负责上传下载的后台线程。这两个目录的文件都是按关键字抽样阅读，`obj_stat_accessor*`、`byte_slice_*`、`stream_reader*`、`persist_result_handler_impl.cpp` 的正文没有读。

**`bg_task`、`compaction`、`tracer`（后台任务）。** 每类后台工作有一个线程和一个阻塞队列：`BGTaskProcessor` 负责检查点与清理，`CompactionProcessor`、`OptimizationProcessor`、`DumpIndexProcessor`、`MemIndexAppender` 各管一类任务，`PeriodicTriggerThread` 按间隔投递任务。`DBTCompactionAlg` 按行数给段分层，同一层凑够 M 个段就合并。`MemIndexTracer` 统计内存索引的用量，超过限额时提议转储。`new_compaction_alg_impl.cpp` 通读，`compaction_process_impl.cpp` 读了 60-105、150-215、280-324，其余抽样，`optimization_process*` 和 `segment_sealing_tasks/` 没有读。

**`column_vector`、`common`、`definition` 与快照。** `ColumnVector` 是内存里的列向量，由数据缓冲、空值位图和尾指针组成。`VectorBuffer` 用 `std::variant` 在自有内存和缓冲句柄之间切换。`VarBufferManager` 管理变长数据。`Value` 表示单个值。`Selection` 是 `u16` 行号数组。`TableDef` 和 `IndexBase` 自带 `WriteAdv` 与 `ReadAdv` 序列化函数。`SnapshotInfo` 层次用 JSON 序列化。这些文件都只做了关键字抽样：`column_vector_impl.cpp`（3226 行）只看了十余行，`value_impl.cpp`、`snapshot_info_impl.cpp`、`json_manager*`、`roaring_bitmap.cppm` 的正文和 `definition/` 下各 `index_*` 文件没有读。

另有一个范围说明：导入导出的格式解析（CSV、JSONL、Parquet）不在 `src/storage` 下，存储层只有 `NewTxn::Import` 这个落盘入口；格式解析在执行层的导入导出算子里，本次没有阅读。

### 5.5 各类索引、SIMD、分词与检索相关的执行算子

这部分代码的主体是「编译期策略组合的模板内核，加运行期 `std::variant` 类型擦除」。阅读中确认的、容易想当然的事实有以下几条：
- 没有 `abstract_hnsw` 文件，`AbstractHnsw` 是 `hnsw_handler.cppm:39` 的一个 `using` 别名。
- 没有 `bm_posting` 文件，BMP 的倒排结构在 `sparse/bmp_ivt.cppm`。
- `knn_filter` 不在 `knn_index` 顶层，在 `src/function/table/knn_filter.cppm`。
- HNSW 没有 visited list 池，每次搜索新建一个 `std::vector<bool>`。
- HNSW 没有全局读写锁，只有每顶点 `shared_mutex` 加一把入口点互斥锁。
- HNSW 图内没有删除操作，删除靠执行层位图过滤。
- 距离函数没有用 AVX512 掩码处理尾部，尾部用标量函数补算；掩码加载只出现在 MaxSim 的位向量内积里。
- “布隆过滤器”实际是 binary fuse filter（xor 过滤器的改进型），由第三方头 `binaryfusefilter.h` 实现。
- 全文检索没有独立的 WAND 或 MaxScore 文件，只有 Block-Max WAND 的排序版、堆版，以及批量 OR。
- 范围内没有发现 CRTP（在 knn_index、invertedindex、secondary_index、fast_rough_filter、common/simd 中 grep `static_cast<Derived` 等模式无命中）。
- `common/utility/spinlock.cppm` 存在，但 knn_index、invertedindex、secondary_index 三个目录没有引用它。
- 宏 `INDEX_HANDLER` 在 `src/storage` 和 `src/executor` 下没有任何引用。

#### 5.5.1 knn_hnsw
- **职责**：HNSW（分层可导航小世界图，一种近似最近邻图索引）的构建、搜索、压缩和序列化。
- **关键类**：`KnnHnswBase<VecStoreType, LabelType, bool OwnMem>` 及派生 `KnnHnsw`。`OwnMem=false` 的偏特化是只读视图，直接指向 mmap 缓冲区。
- **策略类**：`VecStoreType`（如 `PlainL2VecStoreType<float>`、`LVQCosVecStoreType<float,i8>`、`RabitqIPVecStoreType<float>`）打包了 `Meta`、`Inner`、`Distance`、`QueryType` 等成员类型。
- **存储**：`DataStore` 按 2 的幂大小分 chunk，每个 chunk 含向量区、图区、标签数组和每顶点锁数组。
- **图布局**：第 0 层每顶点是定长记录 `VertexL0{layer_n_, layers_p_, neighbor_n_, neighbors_[]}`，在一个 `char[]` 里连续存放；高层按顶点另行 `new char[]`。
- **算法要点**：
  - 层数按 `-ln(U)·1/ln(M)` 取整，第 0 层最大度为 2M。
  - `SearchLayer` 用 `std::priority_queue`（存负距离）做候选堆，用 `HeapResultHandler` 做定长结果堆。
  - 邻居选择是启发式裁剪：候选到已选任一邻居的距离小于它到基点的距离就丢弃。
  - 插入时对新顶点和被回连的邻居各加独占锁，搜索时对被展开顶点加共享锁。
- **量化**：
  - LVQ（局部自适应标量量化）对每个向量减全局均值后，按自身最大最小值量化成 i8，并缓存范数项。
  - RaBitQ 用随机正交矩阵（Givens 旋转生成）旋转后，按符号取 1 比特编码。
  - LSG 是距离包装器，把距离除以两端点局部平均距离几何均值的 alpha 次方。
- **类型擦除**：`AbstractHnsw` 是一个很长的 `std::variant<unique_ptr<KnnHnsw<…>>…, nullptr_t>`，`HnswHandler` 用 `std::visit` 加 `if constexpr` 分发。
- **所需 C++**：模板成员类型与 `typename`/`template` 消歧、偏特化、concept、`if constexpr`、柔性数组与 `reinterpret_cast`、ref 限定成员函数（`&&`）、`shared_mutex`。
- **所需数学**：HNSW 论文算法 1 到 5、标量量化误差、内积与 L2 的展开恒等式、正交变换。
- **通读**：`hnsw_alg.cppm`、`hnsw_common.cppm`、`data_store_util.cppm`、`hnsw_util.cppm`、`graph_store.cppm`（1–300、318–474）。
- **抽样**：
  - `data_store.cppm`（600–720 加全文件骨架 grep）
  - `lvq_vec_store.cppm`（骨架）
  - `rabitq_vec_store.cppm`（30–130 加骨架）
  - `dist_func_l2.cppm`（30–265）
  - `dist_func_ip.cppm`、`dist_func_cos.cppm`、`dist_func_lsg_wrapper.cppm`（grep）
  - `hnsw_handler.cppm`（40–220、314–381）
  - `hnsw_handler_impl.cpp`（270–300 加 grep）
  - `vec_store_type.cppm`、`hnsw_lsg_builder.cppm`（grep）
- **未读**：`plain_vec_store.cppm` 和 `sparse_vec_store.cppm` 的正文、`dist_func_sparse_ip.cppm`。

#### 5.5.2 knn_ivf
- **职责**：IVF（倒排文件索引：先聚类，再只扫描最近的若干簇）。
- **关键类**：`IVF_Index_Storage` 包含质心存储和抽象基类 `IVF_Parts_Storage`。后者按枚举非类型模板参数特化出 `kPlain`、`kScalarQuantization`、`kProductQuantization` 三种 `IVF_Parts_Storage_Info`。
- **算法要点**：
  - k-means 的簇数默认是 `sqrt(n)·ratio`，最多迭代 10 轮。
  - 分配步骤走 SIMD 加矩阵乘的 top-1 搜索；空簇从最大簇分裂，并对质心做 ±ε 扰动。
  - SQ 和 PQ 都对“向量减质心”的残差编码。PQ 预存 `-0.5·‖c‖²`，查询时建内积表。
  - nprobe 用 `nth_element` 或 top-k 搜索选簇。
  - 内存索引先攒原始向量，数量达到阈值后才训练。
- **所需知识**：Lloyd 迭代、乘积量化的非对称距离计算、`std::function` 回调、模板模板参数、`atomic_flag`。
- **抽样**：
  - `ivf_index_storage.cppm`（30–175）
  - `ivf_index_storage.cpp`（290–345 加 grep）
  - `kmeans_partition.cppm`（30–301 的 grep）
  - `ivf_index_storage_parts_impl.cpp`（1–455 的 grep）
  - `ivf_index_search.cppm`、`ivf_index_data_in_mem_impl.cpp`、`heap_twin_operation.cppm`（grep）
- **未读**：`ivf_index_data_impl.cpp`、`ivf_index_util_func.cppm`、`vector_distance.cppm`，以及 `ivf_index_storage_parts_impl.cpp` 的 455 行以后。

#### 5.5.3 knn_flat、merge_knn、result_handler、knn_distance、knn_filter
- **职责**：暴力搜索与 top-k 收集。
- **result_handler**：有三种收集器。`HeapResultHandler` 是手写的 1 起始下标二叉堆；`ReservoirResultHandler` 的容量是 2k，满了用三数取中划分；`SingleBestResultHandler` 只留最优一个。
- **knn_flat**：BLAS 版用 `‖x‖²+‖y‖²−2x·y` 加分块矩阵乘。
- **merge_knn**：`MergeKnn<QueryElemType, C, DistType>` 以模板模板参数 `C` 选大顶或小顶比较器，跨 block 和 segment 合并结果。
- **knn_filter**：`BitmaskFilter` 和 `AppendFilter` 继承 `FilterBase`。
- **抽样**：`result_handler.cppm`（60–170 加骨架）、`merge_knn.cppm`（grep）、`knn_flat_l2_blas.cppm`（grep）、`knn_distance.cppm`（grep）、`knn_filter.cppm`（grep）。
- **未读**：`merge_knn_impl.cpp` 和其余 10 个 `knn_flat_*` 文件。

#### 5.5.4 sparse（BMP、LinScan）
- **职责**：稀疏向量内积检索。
- **BMP**（Block-Max Pruning，代码注释注明参考 pisa-engine/BMP）有两个结构：
  - 正排 `BlockFwd`：按 block 存词项到（块内偏移, 值）的映射。
  - 倒排 `BMIvt`：每个词项存各 block 的最大分，以及第 k 大分数 `kth`。
- **查询流程**：先累加各 block 的上界，用 `kth` 得到初始阈值并过滤；再按上界降序逐块精算；当 `ub·alpha < 堆顶` 时提前停止。`beta` 控制只保留查询里权重最大的一部分词项。
- **优化**：`Optimize` 可做 BP 重排（递归图二分，多线程，用原子数组缓存增益）。
- **类型擦除**：同样是 `std::variant`。
- **LinScan**：按预算累加倒排表。
- **抽样**：`bmp_alg.cppm`（82–138 加骨架）、`bmp_ivt.cppm`、`bmp_fwd.cppm`、`bp_reordering.cppm`、`linscan_alg.cppm`、`bmp_util.cppm`、`bmp_handler.cppm`（均为 grep）。
- **未读**：`bmp_handler_impl.cpp`、`sparse_test_util.cppm`。

#### 5.5.5 knn_diskann
- **职责**：Vamana 图加 PQ 的磁盘索引。
- **关键类与算法**：
  - `MemVamana<VectorDataType, LabelType, MetricType metric>`：入口是 medoid（中心点）；`IterateToFixedPoint` 做贪心搜索；`OccludeList` 实现 RobustPrune，alpha 从 1 逐步乘 1.2 增大；`InterInsert` 加反向边；每个节点一把 `std::mutex`。
  - PQ 训练：k-means++ 选初值，再跑 Lloyd。
  - `PqFlashIndex::CachedBeamSearch`：按扇区对齐读盘，用 PQ 距离导航，用全精度距离重排。
- **抽样**：`vamana_alg.cppm`、`diskann_partition_and_pq.cppm`、`pq_flash_index.cppm`、`inner/diskann_utils.cppm`（均为 grep 骨架）。
- **未读**：`diskann_index_data.cppm`、`knn_diskann.cppm`、`diskann_dist_func.cppm`、`inner/diskann_mem_graph_store.cppm`；`inner/diskann_mem_data_store.cppm` 只看了类名与对齐分配两行。

#### 5.5.6 emvb、plaid、smve、multivector
- **共同目标**：多向量（tensor）检索的 MaxSim，即每个查询 token 取文档各 token 的最大相似度，再求和。
- **EMVB**：
  - `EMVBSearch<u32 FIXED_QUERY_TOKEN_NUM>` 显式实例化 32 到 256 共 8 档。
  - 用 `std::bitset` 记录质心与查询 token 的命中关系，用 AVX2 的 movemask 加压缩把超阈值下标写出。
  - 用 `index_sequence` 加折叠表达式，按 32 宽度展开 MaxSim。
  - 残差用 PQ 或 OPQ 编码，OPQ 的旋转矩阵由 Jacobi SVD 求得。
- **PLAID**：README 注明是 next-plaid 的移植。流程是每个 token 取前 n_ivf_probe 个质心，收集候选，用质心分数近似 MaxSim，再对前 n_full_scores 个解压残差精排。残差按分位数分桶，量化成 2 或 4 比特。
- **SMVE**：随机投影后做每 token top-k 稀疏化，再池化成稀疏向量，内部复用 BMP，最后做精确 MaxSim 重排。
- **抽样**：`emvb_search_impl.cpp`、`emvb_shared_vec.cppm`、`product_quantizer*`、`plaid_index_impl.cpp`（1477–1510 加 grep）、`plaid_quantizer_impl.cpp`、`smve_transform_impl.cpp`，以及 PLAID 的 README。
- **未读**：`emvb_index_impl.cpp`、`plaid_index_in_mem*`、`plaid_index_disk_merger*`、`plaid_global_centroids*`、`smve_index_impl.cpp`。

#### 5.5.7 invertedindex
- **写入路径**：
  - `MemoryIndexer::Insert` 把一批行交给线程池里的 `ColumnInverter`，后者完成分词，并对（词项引用, 文档号, 位置）三元组做基数排序。
  - 排好的批次放进 `Ring`（用序号保序的环形缓冲）。
  - `CommitSync` 按顺序生成 posting，`PostingWriter` 内含 `DocListEncoder` 和 `PositionListEncoder`。
- **posting 格式**：
  - 文档号和位置都存增量。
  - 每 128 条一块，文档号、词频、位置这些 u32 字段用 `SIMDBitPacking` 编码；`NewPForDeltaCompressor` 只用于 u16 字段（跳表里的 block-max 百分比），u32 的 PForDelta 版本已被注释掉。
  - 跳表项带 block-max 的词频和“词频/文档长度”百分比。
- **词典**：FST（有限状态转换器，共享前缀和后缀的有序映射），是 BurntSushi/fst 的 C++ 简化移植。
- **离线构建**：溢写文件后，用败者树（代码注明源自 tlx）做外部归并。
- **段合并**：`ColumnIndexMerger` 用优先队列按词项归并各段，`PostingMerger` 负责重定位文档号。
- **列长度**：每个文档一个 u32，存在 `.len` 文件里。
- **查询路径**：
  - `QueryNode` 树先经 `GetOptimizedQueryTree` 优化，再由虚函数 `CreateSearch` 生成 `DocIterator` 树。
  - 迭代器种类有 Term、Phrase、And、Or（手写堆）、AndNot、MinimumShouldMatch、BlockMaxWand、HeapBlockMaxWand、BatchOr、Filter、ScoreThreshold。
  - 执行层把结果堆的阈值回灌给迭代器。
- **BM25**：`BM25Ranker` 里 k1=1.2、b=0.75；`TermDocIterator::InitBM25Info` 的 k1、b、delta 由参数传入。
- **抽样**：
  - 写入侧：`memory_indexer.cppm`、`memory_indexer_impl.cpp`（grep 全流程）、`ring.cppm`、`column_inverter*`、`posting_writer_impl.cpp`
  - 格式：`format/` 下的 `doc_list_encoder_impl`、`posting_field`、`skiplist_reader_impl`、`skiplist_writer_impl`、`posting_decoder_impl`、`position_list_encoder_impl`
  - 词典：`fst/` 下的 `build`、`build_impl`、`fst`、`registry`、`node`
  - 查询：`search/` 下的 `query_node`、`query_node_impl`、`doc_iterator`、`blockmax_wand_iterator_impl`、`phrase_doc_iterator_impl`、`and_iterator_impl`、`or_iterator`、`score_result_heap`、`term_doc_iterator_impl`
  - 公共：`common/` 下的 `loser_tree`、`external_sort_merger`、`skiplist`
- **通读**：`bm25_ranker.cppm`、`bm25_ranker_impl.cpp`、`vbyte_compress_encoder.cppm` 的实现部分。
- **未读**：`highlighter*`、`rank_feature*`、`minimum_should_match*`、`batch_or_iterator` 正文、`heap_blockmax_wand_iterator_impl.cpp` 正文、`aho_corasick*`、`external_sort_merger_impl.cpp`、`disk_segment_reader*`、`column_index_reader_impl.cpp`。

#### 5.5.8 secondary_index、fast_rough_filter、json_index
- **二级索引**：
  - 键先由 concept 分派的 `ConvertToOrdered` 转成可排序类型，字符串转成 u64 哈希。
  - 高基数版本存有序键数组，上面建 PGM 学习索引（分段线性模型，给出位置和误差区间）。
  - 低基数版本存唯一键，每个键配一个 Roaring 位图。
  - 内存态用 `RcuMultiMap`；chunk 合并用优先队列做多路归并。
- **粗过滤器**：
  - `FastRoughFilter` 包含 `MinMaxDataFilter` 和 `ProbabilisticDataFilter`。前者每列是一个 `std::variant<monostate, InnerMinMaxDataFilterT<…>…>`，后者每列是一个 `binary_fuse8`。
  - 用 `atomic_flag` 标记构建完成。
- **json_index**：`JsonFlattener` 把 JSON 展平成 `路径:类型:值` 形式的词项。
- **抽样**：以上文件均为 grep 骨架。
- **未读**：`secondary_index_in_mem_impl.cpp` 正文、`common_query_filter_impl.cpp`、`min_max_data_filter_impl.cpp`、`fast_rough_filter_impl.cpp` 大部分。

#### 5.5.9 common/simd
- **CPU 检测**：`NGT_CpuInfo_SimdType.h`（文件名显示来自 NGT）用 `__builtin_cpu_supports`，结果缓存在函数内静态对象里。
- **分发**：`simd_init_impl.cpp` 的每个 `Get_*_ptr()` 先用 `#if defined(__AVX512F__)` 做编译期门控，再做运行时判断，返回函数指针。`SIMD_FUNCTIONS` 结构体把所有指针收拢成一个懒初始化单例。距离策略类在构造时按维度是否为 16、32、64 的倍数，选整块版或 `Residual` 版。
- **intrinsics 模式**：`loadu` 加 `fmadd`，或 `sub` 加 `mul` 加 `add`；水平求和用 `_mm512_reduce_add_ps`，或写入 `alignas` 数组后标量相加，或用 `hsum_*` 工具函数；i8 内积用 `maddubs` 加 `madd`；尾部用标量 BF 函数补齐。
- **通读**：`simd_init.cppm`、`simd_functions.cppm`、`simd_init_h.cpp`。
- **抽样**：`simd_init_impl.cpp`（1–141 的 grep、76–96）、`hnsw_simd_func.cppm`（964–1010 加 grep）、`distance_simd_functions_impl.cpp`（20–231 的 grep）、`simd_common_tools.cppm`、`emvb_simd_funcs.cppm`、`maxsim_simd_funcs.cppm`、`batch_bm25_simd_funcs.cppm`。
- **未读**：`search_top_k_sgemm.cppm`、`diskann_simd_func.cppm`。

#### 5.5.10 common/analyzer、utility、memory
- **分词器体系**：
  - 基类 `Analyzer` 的 `Analyze` 调虚函数 `AnalyzeImpl(input, data, HookType func)`，通过 C 风格回调把词项追加到 `TermList`（继承 `std::deque<Term>`）。
  - `CommonLanguageAnalyzer` 是模板方法模式，子类实现 `Parse`、`NextToken`、`IsAlpha` 等；`StandardAnalyzer` 和 `ChineseAnalyzer`（持有 `cppjieba::Jieba*`）继承它。
  - `NGramAnalyzer` 按 UTF-8 码点滑窗。
  - `RAGAnalyzer` 依赖 Darts 双数组 trie、OpenCC、RE2。实现文件 2818 行，头文件注释以 Python 版行为为对照。未读其正文。
  - `AnalyzerPool` 用 constexpr FNV-1a 哈希做 `switch`。
- **未读**：`ik/`、`stemmer/`、日文和韩文分词器。
- **utility 与 memory**：倒排索引用到 `radix_sort.h` 的 `ShiftBasedRadixSorter` 和 `memory/byte_slice`。只看了类名，未读正文。

#### 5.5.11 执行层
- **knn scan**：`PhysicalKnnScan` 分两条路径。
  - 无索引的 block：先算过滤位图，再叠加删除位图，然后暴力扫描。
  - 有索引的 segment：从 `CommonQueryFilter` 取位图。位图非全真时用 `BitmaskFilter`，否则用 `AppendFilter`（只挡住超出可见行数的偏移）。内存索引带锁搜索，chunk 索引不带锁。
  - `ef` 从查询参数解析。
- **match**：`PhysicalMatch` 把 `FilterQueryNode` 包在查询树外层，过滤在迭代器层完成。
- **match tensor**：`PhysicalMatchTensorScan` 分别调 EMVB、PLAID 的 `SearchWithBitmask`，SMVE 则走 BMP 加 MaxSim 重排。
- **fusion**：`PhysicalFusion` 实现 RRF、weighted_sum（可选 atan、min_max、l2 归一化）、max，以及 match_tensor 重排。
- **抽样**：`physical_fusion_impl.cpp`、`physical_knn_scan_impl.cpp`、`physical_match_impl.cpp`、`physical_match_sparse_scan_impl.cpp`、`physical_match_tensor_scan_impl.cpp`（均为 grep）。
- **未读**：`physical_index_scan_impl.cpp`、`physical_merge_*`。


## 6. 数据库设计与各子模块的知识点表

### 6.2 解析、类型系统、绑定与计划、优化器、表达式与函数

本表范围内没有检索到用户自定义字面量（`operator""`）和模板模板参数，所以没有对应条目。优化器里没有独立的谓词下推规则和常量折叠规则，谓词下推是在 `IndexScanBuilder` 与 `ApplyFastRoughFilter` 两条规则内部完成的。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-PAR-01 | flex 生成可重入、与 bison 桥接、带位置的扫描器 | `src/parser/generate_parser.sh:1` | `flex -di --reentrant --bison-bridge --bison-location` | 工具-flex-bison |
| I-PAR-02 | bison 从 .y 生成 .cpp 和头文件 | `src/parser/generate_parser.sh:2` | `bison -Wall -v -oparser.cpp --defines=parser.h parser.y` | 工具-flex-bison |
| I-PAR-03 | 搜索词法器用 flex 的 C++ 模式（`-+`）生成 | `src/parser/generate_parser.sh:7` | `flex -+dvB8 -Cem -osearch_lexer.cpp search_lexer.l` | 工具-flex-bison |
| I-PAR-04 | flex 选项：不需要 yywrap、unput、input | `src/parser/lexer.l:14` | `%option noyywrap nounput noinput` | 工具-flex-bison |
| I-PAR-05 | 关键字大小写不敏感 | `src/parser/lexer.l:18` | `%option case-insensitive` | 工具-flex-bison |
| I-PAR-06 | 符号前缀，把 yylex 改名为 sqllex | `src/parser/lexer.l:23` | `%option prefix="sql"` | 工具-flex-bison |
| I-PAR-07 | 排他起始条件，用于单引号字符串 | `src/parser/lexer.l:25` | `%x SINGLE_QUOTED_STRING` | 工具-flex-bison |
| I-PAR-08 | 可重入扫描器里用 thread_local 缓冲区 | `src/parser/lexer.l:7` | `static thread_local std::stringstream string_buffer;` | C++语法 |
| I-PAR-09 | 单字符记号直接返回字符值 | `src/parser/lexer.l:242` | `{ return yytext[0]; }` | 工具-flex-bison |
| I-PAR-10 | 标识符用 strdup 放入语义值，由语法动作 free | `src/parser/lexer.l:270` | `yylval->str_value = strdup(yytext);` | 数据库-解析 |
| I-PAR-11 | 字符串结束时切回 INITIAL 状态 | `src/parser/lexer.l:277` | `BEGIN INITIAL; yylval->str_value = strdup(string_buffer.str().c_str());` | 工具-flex-bison |
| I-PAR-12 | 纯（可重入）解析器 | `src/parser/parser.y:77` | `%define api.pure full` | 工具-flex-bison |
| I-PAR-13 | 解析器符号前缀，生成 sqlparse | `src/parser/parser.y:82` | `%define api.prefix {sql}` | 工具-flex-bison |
| I-PAR-14 | 给 yyparse 追加扫描器和结果对象两个参数 | `src/parser/parser.y:85` | `%parse-param {void *scanner} {infinity::ParserResult* result}` | 工具-flex-bison |
| I-PAR-15 | `%union` 语义值里全是裸指针 | `src/parser/parser.y:111` | `infinity::BaseStatement*   base_stmt;` | 工具-flex-bison |
| I-PAR-16 | `%token` 声明带类型的终结符 | `src/parser/parser.y:392` | `%token <str_value>              IDENTIFIER STRING` | 工具-flex-bison |
| I-PAR-17 | `%type` 声明非终结符的语义类型 | `src/parser/parser.y:460` | `%type <expr_t>                  expr expr_alias column_expr function_expr` | 工具-flex-bison |
| I-PAR-18 | 无结合性的比较运算符 | `src/parser/parser.y:506` | `%nonassoc   '=' EQUAL NOT_EQ LIKE` | 工具-flex-bison |
| I-PAR-19 | 左结合；声明越靠后优先级越高 | `src/parser/parser.y:511` | `%left       '*' '/' '%'` | 工具-flex-bison |
| I-PAR-20 | `%destructor` 在出错时回收栈上的半成品 | `src/parser/parser.y:258` | `fprintf(stderr, "destroy expression array\n");` | 工具-flex-bison |
| I-PAR-21 | 位置跟踪：`YY_USER_ACTION` 宏更新 yylloc | `src/parser/parser.y:62` | `yylloc->first_line = yylloc->last_line;` | 工具-flex-bison |
| I-PAR-22 | 根规则把结果写入外部对象 | `src/parser/parser.y:519` | `result->statements_ptr_ = $1;` | 数据库-解析 |
| I-PAR-23 | 语义动作里用 `$$`/`$1` 构造 AST | `src/parser/parser.y:525` | `$$ = new std::vector<infinity::BaseStatement*>();` | 数据库-解析 |
| I-PAR-24 | 语义检查失败时调 yyerror 再 YYERROR，无 error 记号恢复 | `src/parser/parser.y:1533` | `"Offset expression isn't valid without Limit expression"` | 数据库-解析 |
| I-PAR-25 | yyerror 把消息和列号写入结果 | `src/parser/parser.y:4485` | `result->error_message_ = std::string(msg) + ", "` | 数据库-解析 |
| I-PAR-26 | SELECT 语法含 HIGHLIGHT 和 SEARCH 子句 | `src/parser/parser.y:1563` | `SELECT distinct expr_array highlight_clause from_clause search_clause` | 数据库-解析 |
| I-PAR-27 | MATCH VECTOR 语法规则 | `src/parser/parser.y:3063` | `match_vector_expr : MATCH VECTOR '(' expr ',' expr ',' STRING ',' STRING ','` | 数据库-解析 |
| I-PAR-28 | 动作里用 dynamic_cast 区分常量向量与函数表达式 | `src/parser/parser.y:3080` | `if (auto* const_expr = dynamic_cast<infinity::ConstantExpr*>($6)) {` | C++语法 |
| I-PAR-29 | unique_ptr 构造后 release 成裸指针交给 bison | `src/parser/parser.y:3024` | `$$ = match_tensor_expr.release();` | C++语法 |
| I-PAR-30 | FUSION 语法规则 | `src/parser/parser.y:3411` | `fusion_expr : FUSION '(' STRING ')' {` | 数据库-解析 |
| I-PAR-31 | AND/OR 在 AST 里是名为 and/or 的函数调用 | `src/parser/parser.y:3748` | `func_expr->func_name_ = "and";` | 数据库-解析 |
| I-PAR-32 | EMBEDDING(元素类型, 维度) 列类型语法 | `src/parser/parser.y:954` | `EMBEDDING '(' BIT ',' LONG_VALUE ')'` | 数据库-解析 |
| I-PAR-33 | ARRAY 嵌套类型递归文法 | `src/parser/parser.y:1020` | `ARRAY '(' column_type ')' {` | 数据库-解析 |
| I-PAR-34 | JSON 列类型 | `src/parser/parser.y:923` | `JSON { $$ = new infinity::ColumnType{infinity::LogicalType::kJson` | 数据库-解析 |
| I-PAR-35 | SQLParser 构造时初始化可重入扫描器 | `src/parser/sql_parser.cpp:29` | `if (sqllex_init(&scanner_)) {` | 工具-flex-bison |
| I-PAR-36 | 把字符串装入扫描缓冲区 | `src/parser/sql_parser.cpp:38` | `state_ = sql_scan_string(sql_text.c_str(), scanner_);` | 工具-flex-bison |
| I-PAR-37 | 调用生成的 yyparse（改名为 sqlparse） | `src/parser/sql_parser.cpp:42` | `if (sqlparse(scanner_, result)) {` | 工具-flex-bison |
| I-PAR-38 | parser 目录的包装模块：头文件加 `export using` | `src/parser/sql_parser.cppm:22` | `export using infinity::SQLParser;` | 模块 |
| I-PAR-39 | bison 的 C++ 骨架 | `src/parser/search_parser.y:6` | `%skeleton "lalr1.cc"` | 工具-flex-bison |
| I-PAR-40 | variant 语义值，可放非平凡类型 | `src/parser/search_parser.y:12` | `%define api.value.type variant` | 工具-flex-bison |
| I-PAR-41 | 非终结符类型直接是 unique_ptr | `src/parser/search_parser.y:75` | `%type <std::unique_ptr<QueryNode>>  topLevelQuery query clause term` | 工具-flex-bison |
| I-PAR-42 | flex 的 C++ 扫描器指定派生类 | `src/parser/search_lexer.l:32` | `%option yyclass="infinity::SearchScannerInfinitySyntax"` | 工具-flex-bison |
| I-PAR-43 | 用宏给包含进来的类改名，一份头文件复用为多个类 | `src/parser/search_lexer.l:8` | `#define SearchScannerDerived SearchScannerInfinitySyntax` | C++语法 |
| I-PAR-44 | 多重继承：自定义接口加 yyFlexLexer | `src/parser/search_scanner_derived.h:19` | `class SearchScannerDerived final : public SearchScanner, public yyFlexLexer {` | C++语法 |
| I-PAR-45 | 语句基类带虚析构，StatementType 枚举在同文件 26 行 | `src/parser/base_statement.h:54` | `virtual ~BaseStatement() = default;` | 数据库-解析 |
| I-PAR-46 | 表达式 AST 的类型标签枚举 | `src/parser/expr/parsed_expr.h:24` | `enum class ParsedExprType {` | 数据库-解析 |
| I-PAR-47 | SELECT 语句成员是「指向 vector 的裸指针，元素也是裸指针」 | `src/parser/statement/select_statement.h:56` | `std::vector<ParsedExpr *> *select_list_{nullptr};` | C++语法 |
| I-PAR-48 | UNION 等集合运算用链表串起多个 SELECT | `src/parser/statement/select_statement.h:69` | `SelectStatement *nested_select_{nullptr};` | 数据库-解析 |
| I-PAR-49 | KNN 查询向量是 void* 加元素类型枚举 | `src/parser/expr/knn_expr.h:51` | `void *embedding_data_ptr_{}; // Pointer to the embedding data` | 数据库-解析 |
| I-PAR-50 | 析构时按元素类型 reinterpret_cast 再 delete[] | `src/parser/expr/knn_expr.cpp:46` | `double *data_ptr = reinterpret_cast<double *>(embedding_data_ptr_);` | C++语法 |
| I-PAR-51 | 以「指针的引用」接收所有权 | `src/parser/expr/match_tensor_expr.h:37` | `void SetSearchMethod(char *&raw_search_method);` | C++语法 |
| I-PAR-52 | MATCH TENSOR 查询张量存为字节数组 | `src/parser/expr/match_tensor_expr.h:49` | `std::unique_ptr<char[]> query_tensor_data_ptr_;` | 数据库-解析 |
| I-PAR-53 | MATCH SPARSE 查询向量仍是常量表达式 | `src/parser/expr/match_sparse_expr.h:55` | `std::unique_ptr<ConstantExpr> query_sparse_expr_{};` | 数据库-解析 |
| I-PAR-54 | FUSION 可内嵌一个 MATCH TENSOR 做重排 | `src/parser/expr/fusion_expr.h:38` | `std::unique_ptr<MatchTensorExpr> match_tensor_expr_{nullptr};` | 数据库-解析 |
| I-PAR-55 | SEARCH 子句把匹配表达式与融合表达式分开存放 | `src/parser/expr/search_expr.h:40` | `std::vector<FusionExpr *> fusion_exprs_{};` | 数据库-解析 |
| I-PAR-56 | 稀疏向量字面量是（下标数组, 值数组） | `src/parser/expr/constant_expr.h:90` | `std::pair<std::vector<int64_t>, std::vector<int64_t>> long_sparse_array_{};` | 数据库-解析 |
| I-TYP-01 | LogicalType 枚举（embedding、tensor、sparse、multivector、array、json 都在内） | `src/parser/type/logical_type.h:43` | `enum class LogicalType : int8_t {` | 数据库-解析 |
| I-TYP-02 | 稀疏向量由下标和值两个 embedding 组成 | `src/parser/type/logical_type.h:109` | `// composed of two embedding, one for index, one for value` | 数据库-解析 |
| I-TYP-03 | 枚举转底层整数的 constexpr 辅助函数 | `src/parser/type/logical_type.h:130` | `constexpr auto to_underlying_val(LogicalType type)` | C++语法 |
| I-TYP-04 | DataType 是 LogicalType 加共享的 TypeInfo | `src/parser/type/data_type.h:198` | `std::shared_ptr<TypeInfo> type_info_{nullptr};` | 数据库-解析 |
| I-TYP-05 | 成员函数模板的全特化声明 | `src/parser/type/data_type.h:239` | `std::string DataType::TypeToString<BooleanT>();` | 模板与泛型 |
| I-TYP-06 | 纯虚的相等运算符 | `src/parser/type/type_info.h:63` | `virtual bool operator==(const TypeInfo &other) const = 0;` | C++语法 |
| I-TYP-07 | EmbeddingInfo 保存元素类型和维度 | `src/parser/type/info/embedding_info.h:33` | `class EmbeddingInfo : public TypeInfo {` | 数据库-解析 |
| I-TYP-08 | bit 向量按位打包的字节数计算 | `src/parser/type/complex/embedding_type.h:132` | `size_t byte_count = (dimension + 7) >> 3;` | C++语法 |
| I-TYP-09 | 用别名把 SQL 类型映射到 C++ 存储类型 | `src/parser/type/internal_types.h:119` | `using MultiVectorT = MultiVectorType;` | 数据库-解析 |
| I-TYP-10 | 位域带默认成员初始化（C++20） | `src/parser/type/complex/varchar.h:55` | `uint64_t length_ : 24 = 0;` | C++语法 |
| I-TYP-11 | 匿名 union：短字符串内联，长字符串存前缀和偏移 | `src/parser/type/complex/varchar.h:57` | `InlineVarchar short_;` | C++语法 |
| I-TYP-12 | 张量值只有 8 字节，用 static_assert 固定布局 | `src/parser/type/complex/tensor_type.h:30` | `static_assert(sizeof(TensorType) == sizeof(uint64_t));` | C++语法 |
| I-TYP-13 | 匿名 union 加匿名 struct 做 64 位行号的两种视图（36–47 行） | `src/parser/type/complex/row_id.h:42` | `uint32_t segment_offset_;` | C++语法 |
| I-TYP-14 | packed 属性的结构体 | `src/parser/type/heterogenous/mixed_type.h:33` | `struct __attribute__((packed)) MixedType : public BaseMixedType {` | C++语法 |
| I-TYP-15 | 自定义半精度浮点类型的运算符重载 | `src/parser/type/number/float16.h:53` | `float16_t operator+(float16_t h) const {` | C++语法 |
| I-TYP-16 | 隐藏友元的流输出运算符 | `src/parser/type/number/float16.h:71` | `friend std::ostream &operator<<(std::ostream &os, const float16_t &h) {` | C++语法 |
| I-TYP-17 | concept 定义 | `src/parser/type/serialize.h:26` | `concept POD = std::is_trivial_v<T> && std::is_standard_layout_v<T>;` | 模板与泛型 |
| I-TYP-18 | 指针转整数后做对齐位运算 | `src/parser/type/serialize.h:137` | `ptr = (ptr + t_align - 1) & ~(t_align - 1);` | C++语法 |
| I-PLN-01 | 按语句类型分派构建逻辑计划 | `src/planner/logical_planner_impl.cpp:139` | `switch (statement->Type()) {` | 数据库-计划 |
| I-PLN-02 | const_cast 套 static_cast 的向下转型 | `src/planner/logical_planner_impl.cpp:152` | `const_cast<InsertStatement *>(static_cast<const InsertStatement *>(statement))` | C++语法 |
| I-PLN-03 | 绑定语句生成逻辑计划 | `src/planner/logical_planner_impl.cpp:273` | `this->logical_plan_ = bound_statement_ptr->BuildPlan(query_context_ptr_);` | 数据库-计划 |
| I-PLN-04 | INSERT 值类型不符时插入 CastExpression | `src/planner/logical_planner_impl.cpp:375` | `BoundCastFunc cast = CastFunction::GetBoundFunc(value_type, *table_column_type);` | 数据库-计划 |
| I-PLN-05 | EXPLAIN AST 直接打印语法树 | `src/planner/logical_planner_impl.cpp:2296` | `Status status = ExplainAST::Explain(statement->statement_, texts_ptr);` | 数据库-计划 |
| I-PLN-06 | BindContext 父指针是裸指针，子上下文是 shared_ptr | `src/planner/bind_context.cppm:74` | `BindContext *parent_{nullptr};` | 数据库-计划 |
| I-PLN-07 | 名字到表绑定的映射 | `src/planner/bind_context.cppm:84` | `std::unordered_map<std::string, std::shared_ptr<Binding>> binding_by_name_;` | 数据库-计划 |
| I-PLN-08 | 当前层找不到列时递归父层，depth 加一 | `src/planner/bind_context_impl.cpp:339` | `return parent_->ResolveColumnId(column_identifier, depth + 1);` | 数据库-计划 |
| I-PLN-09 | 关联列登记到上下文 | `src/planner/expression_binder_impl.cpp:441` | `bind_context_ptr->AddCorrelatedColumnExpr(column_expr);` | 数据库-计划 |
| I-PLN-10 | 子查询绑定时新建以当前上下文为父的 BindContext | `src/planner/expression_binder_impl.cpp:1180` | `BindContext::Make(bind_context_ptr);` | 数据库-计划 |
| I-PLN-11 | WHERE 里列名找不到时尝试 SELECT 别名 | `src/planner/binder/where_binder_impl.cpp:52` | `bind_alias_proxy_->BindAlias(*this, expr, bind_context_ptr, depth, root);` | 数据库-计划 |
| I-PLN-12 | 绑定前先展开 `*` | `src/planner/query_binder_impl.cpp:139` | `UnfoldStarExpression(query_context_ptr_, *statement.select_list_,` | 数据库-计划 |
| I-PLN-13 | WHERE 条件按 AND 拆成合取项数组 | `src/planner/query_binder_impl.cpp:201` | `SplitExpressionByDelimiter(where_expr, ConjunctionType::kAnd);` | 数据库-计划 |
| I-PLN-14 | 默认化的三路比较，写成友元 | `src/planner/column_binding.cppm:29` | `friend auto operator<=>(const ColumnBinding &lhs, const ColumnBinding &rhs)` | C++语法 |
| I-PLN-15 | 在 std 命名空间里特化 hash | `src/planner/column_binding.cppm:40` | `class hash<infinity::ColumnBinding> {` | 模板与泛型 |
| I-PLN-16 | 逻辑节点是二叉树，子节点用 shared_ptr | `src/planner/logical_node.cppm:72` | `std::shared_ptr<LogicalNode> left_node_{};` | 数据库-计划 |
| I-PLN-17 | 用 reinterpret_cast 做未检查的向下转型 | `src/planner/logical_node.cppm:81` | `return reinterpret_cast<TARGET &>(*this);` | C++语法 |
| I-PLN-18 | 逻辑算子类型枚举 | `src/planner/logical_node_type.cppm:24` | `export enum class LogicalNodeType : u8 {` | 数据库-计划 |
| I-PLN-19 | MATCH VECTOR 生成 LogicalKnnScan | `src/planner/bound_select_statement_impl.cpp:318` | `auto knn_scan = std::make_shared<LogicalKnnScan>(` | 数据库-计划 |
| I-PLN-20 | 多路召回用 LogicalFusion 合并 | `src/planner/bound_select_statement_impl.cpp:362` | `std::make_shared<LogicalFusion>(bind_context->GetNewLogicalNodeId(),` | 数据库-计划 |
| I-PLN-21 | ORDER BY 加 LIMIT 合并成 Top 节点 | `src/planner/bound_select_statement_impl.cpp:792` | `auto top = std::make_shared<LogicalTop>(bind_context->GetNewLogicalNodeId(),` | 数据库-计划 |
| I-PLN-22 | 非关联标量子查询：limit 1 加 first 聚合加叉积 | `src/planner/subquery/subquery_unnest_impl.cpp:105` | `NewCatalog::GetFunctionSetByName(catalog, "first");` | 数据库-计划 |
| I-PLN-23 | 关联 IN 子查询改写为 mark join | `src/planner/subquery/subquery_unnest_impl.cpp:359` | `JoinType::kMark, alias, join_conditions, root, dependent_join);` | 数据库-计划 |
| I-PLN-24 | 依赖连接下推 | `src/planner/subquery/subquery_unnest_impl.cpp:375` | `dependent_join_flattener.PushDependentJoin(subquery_plan);` | 数据库-计划 |
| I-PLN-25 | 下推经过聚合时把关联列加入分组键 | `src/planner/subquery/dependent_join_flattener_impl.cpp:109` | `aggregate_node->groups_.emplace_back(new_column);` | 数据库-计划 |
| I-PLN-26 | 访问者按表达式子类重载 VisitReplace | `src/planner/logical_node_visitor.cppm:56` | `VisitReplace(const std::shared_ptr<ColumnExpression> &expression);` | 数据库-计划 |
| I-OPT-01 | 规则 1：粗过滤器 | `src/planner/optimizer_impl.cpp:40` | `AddRule(std::make_unique<ApplyFastRoughFilter>());` | 数据库-优化 |
| I-OPT-02 | 规则 2：索引扫描选择 | `src/planner/optimizer_impl.cpp:41` | `AddRule(std::make_unique<IndexScanBuilder>());` | 数据库-优化 |
| I-OPT-03 | 规则 3：列裁剪 | `src/planner/optimizer_impl.cpp:42` | `AddRule(std::make_unique<ColumnPruner>());` | 数据库-优化 |
| I-OPT-04 | 规则 4：延迟加载 | `src/planner/optimizer_impl.cpp:43` | `AddRule(std::make_unique<LazyLoad>());` | 数据库-优化 |
| I-OPT-05 | 规则 5：列重映射 | `src/planner/optimizer_impl.cpp:44` | `AddRule(std::make_unique<ColumnRemapper>());` | 数据库-优化 |
| I-OPT-06 | 规则 6：结果缓存，按配置注册 | `src/planner/optimizer_impl.cpp:46` | `AddRule(std::make_unique<ResultCacheGetter>());` | 数据库-优化 |
| I-OPT-07 | 常量折叠只有注释，优化器内没有对应规则 | `src/planner/optimizer_impl.cpp:57` | `// Expression folding should be done in logical planner before optimizer` | 数据库-优化 |
| I-OPT-08 | 过滤条件拆成索引部分和剩余部分（结构化绑定在 76 行） | `src/planner/optimizer/index_scan_builder_impl.cpp:77` | `FilterExpressionPushDown::PushDownToIndexScan(query_context_,` | 数据库-优化 |
| I-OPT-09 | 用索引扫描替换表扫描 | `src/planner/optimizer/index_scan_builder_impl.cpp:85` | `auto index_scan = std::make_shared<LogicalIndexScan>(` | 数据库-优化 |
| I-OPT-10 | 粗过滤求值器挂到扫描节点 | `src/planner/optimizer/apply_fast_rough_filter_impl.cpp:59` | `FilterExpressionPushDown::PushDownToFastRoughFilter(filter_expression,` | 数据库-优化 |
| I-OPT-11 | 列裁剪删除未引用的投影表达式 | `src/planner/optimizer/column_pruner_impl.cpp:88` | `ClearUnusedExpressions(proj.expressions_, proj.table_index_);` | 数据库-优化 |
| I-OPT-12 | 延迟加载把需要补读的列记到节点上 | `src/planner/optimizer/lazy_load_impl.cpp:108` | `op.set_load_metas(std::make_shared<std::vector<LoadMeta>>(` | 数据库-优化 |
| I-OPT-13 | 列表达式改写为按位置的引用表达式 | `src/planner/optimizer/column_remapper_impl.cpp:108` | `return ReferenceExpression::Make(expression->Type(),` | 数据库-优化 |
| I-OPT-14 | 用 std::function 保存可递归的 lambda | `src/planner/optimizer/result_cache_getter_impl.cpp:48` | `std::function<void(std::shared_ptr<LogicalNode> &)> visit_node = [&]` | C++语法 |
| I-OPT-15 | std::bit_cast 取浮点位模式并翻转符号位，得到可排序整数 | `src/planner/optimizer/index_scan/filter_expression_push_down_helper_impl.cpp:514` | `std::bit_cast<uint64_t>(value) ^ (uint64_t{1} << 63);` | C++语法 |
| I-EXP-01 | 表达式基类继承 enable_shared_from_this | `src/expression/base_expression.cppm:43` | `class BaseExpression : public std::enable_shared_from_this<BaseExpression>` | C++语法 |
| I-EXP-02 | 运行时类型信息 typeid | `src/expression/base_expression.cppm:70` | `const std::type_info &type_info = typeid(*this);` | C++语法 |
| I-EXP-03 | 关联列的判定：depth 大于 0 | `src/expression/column_expression.cppm:71` | `inline bool IsCorrelated() const { return depth_ > 0; }` | 数据库-计划 |
| I-EXP-04 | const 成员用其他成员做默认初始化，依赖声明顺序 | `src/expression/match_tensor_expression.cppm:57` | `const u32 num_of_embedding_in_query_tensor_ = dimension_ /` | C++语法 |
| I-EXP-05 | 子查询表达式独占一个绑定后的 SELECT | `src/expression/subquery_expression.cppm:38` | `std::unique_ptr<BoundSelectStatement> bound_select_statement_ptr_{};` | 数据库-计划 |
| I-FUN-01 | 函数注册入口：先聚合 | `src/function/builtin_functions_impl.cpp:99` | `RegisterAggregateFunction();` | 数据库-函数 |
| I-FUN-02 | 特殊函数（伪列）ROW_ID 等 | `src/function/builtin_functions_impl.cpp:208` | `std::make_shared<SpecialFunction>("ROW_ID", DataType(LogicalType::kBigInt), 1,` | 数据库-函数 |
| I-FUN-03 | 标量函数按类型组合做成员模板全特化 | `src/function/scalar/add_impl.cpp:40` | `inline bool AddFunction::Run(TinyIntT left, TinyIntT right, TinyIntT &result) {` | 模板与泛型 |
| I-FUN-04 | 编译器内建的溢出检测加法 | `src/function/scalar/add_impl.cpp:41` | `if (__builtin_add_overflow(left, right, &result)) {` | C++语法 |
| I-FUN-05 | 取模板静态函数实例的地址作为执行入口 | `src/function/scalar/add_impl.cpp:265` | `&ScalarFunction::BinaryFunctionWithFailure<FloatT, FloatT, FloatT, AddFunction>` | 模板与泛型 |
| I-FUN-06 | 重载集合注册进目录 | `src/function/scalar/add_impl.cpp:358` | `NewCatalog::AddFunctionSet(catalog_ptr, function_set_ptr);` | 数据库-函数 |
| I-FUN-07 | 标量函数的统一函数指针类型 | `src/function/scalar_function.cppm:306` | `using ScalarFunctionTypePtr = void (*)(const DataBlock &,` | 数据库-函数 |
| I-FUN-08 | 依赖名调用成员模板需写 template 关键字 | `src/function/scalar_function.cppm:67` | `Operator::template Run<LeftValueType, RightValueType, TargetValueType>(` | 模板与泛型 |
| I-FUN-09 | 重载决议：逐个候选计算匹配代价 | `src/function/scalar_function_set_impl.cpp:43` | `i64 cost = MatchFunctionCost(function, input_arguments);` | 数据库-函数 |
| I-FUN-10 | 代价并列时报多重匹配错误 | `src/function/scalar_function_set_impl.cpp:78` | `RecoverableError(Status::MultipleFunctionMatched(function, candicates));` | 数据库-函数 |
| I-FUN-11 | 参数代价来自类型转换矩阵 | `src/function/scalar_function_set_impl.cpp:137` | `CastTable::instance().GetCastCost(arg_type.type(), param_type.type());` | 数据库-函数 |
| I-FUN-12 | requires 表达式放在 if constexpr 里探测成员 | `src/function/aggregate_function.cppm:70` | `if constexpr (requires { AggregateState::need_column_vector_; }) {` | 模板与泛型 |
| I-FUN-13 | 聚合状态是按大小分配的原始字节 | `src/function/aggregate_function.cppm:141` | `std::unique_ptr<char[]> InitState() const {` | 数据库-函数 |
| I-FUN-14 | 导出的函数模板，把状态类包成聚合函数 | `src/function/aggregate_function.cppm:156` | `export template <typename AggregateState, typename InputType,` | 模块 |
| I-FUN-15 | 聚合状态对象的类模板全特化 | `src/function/aggregate/sum_impl.cpp:60` | `struct SumState<TinyIntT, BigIntT> {` | 数据库-函数 |
| I-FUN-16 | `__restrict` 指针限定符 | `src/function/aggregate/sum_impl.cpp:66` | `inline void Update(const TinyIntT *__restrict input, size_t idx)` | C++语法 |
| I-FUN-17 | CRTP 单例基类 | `src/function/cast/cast_table.cppm:24` | `export class CastTable : public Singleton<CastTable> {` | 模板与泛型 |
| I-FUN-18 | 转换代价矩阵是二维 std::array | `src/function/cast/cast_table.cppm:32` | `to_underlying_val(LogicalType::kInvalid)> matrix_{};` | 数据库-函数 |
| I-FUN-19 | 矩阵单元：TinyInt 到 SmallInt 代价为 1 | `src/function/cast/cast_table_impl.cpp:39` | `[to_underlying_val(LogicalType::kSmallInt)] = 1;` | 数据库-函数 |
| I-FUN-20 | 无捕获 lambda 隐式转成函数指针 | `src/function/cast/cast_function_impl.cpp:122` | `return BoundCastFunc([](const std::shared_ptr<ColumnVector> &source,` | C++语法 |
| I-FUN-21 | 转换函数由（源类型, 目标类型, 算子）三个模板参数实例化 | `src/function/cast/integer_cast.cppm:46` | `TryCastColumnVector<SourceType, IntegerT, IntegerTryCastToFixlen>` | 模板与泛型 |
| I-FUN-22 | `__VA_OPT__` 递归宏实现 FOR_EACH | `src/function/cast/float_cast.cppm:289` | `#define FOR_EACH(macro, ...) __VA_OPT__(EXPAND(FOR_EACH_HELPER(macro,` | C++语法 |
| I-FUN-23 | 用宏批量生成模板特化 | `src/function/cast/float_cast.cppm:303` | `FOR_EACH(FLOAT16_TRY_CAST_TO_FIXLEN_REUSE, u8, TinyIntT, SmallIntT,` | C++语法 |
| I-FUN-24 | 简写函数模板加参数包完美转发 | `src/function/cast/embedding_cast.cppm:247` | `ColumnVectorSetResult(TensorT &target, auto &&...args)` | 模板与泛型 |
| I-FUN-25 | 变参模板逐层把运行时枚举转成类型参数 | `src/function/cast/embedding_cast.cppm:307` | `EmbeddingTryCastToTensorMultiVector<BooleanT, T...>(` | 模板与泛型 |


### 6.3 执行、调度、入口、网络与集群

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-EXE-01 | 算子基类的统一执行接口，返回值表示这次调用是否做了实际工作 | `src/executor/physical_operator.cppm:64` | `virtual bool Execute(QueryContext *query_context, OperatorState *output_state)` | 数据库-执行 |
| I-EXE-02 | 孩子节点由 `std::unique_ptr` 独占 | `src/executor/physical_operator.cppm:89` | `std::unique_ptr<PhysicalOperator> left_{nullptr};` | C++语法 |
| I-EXE-03 | 算子的可并行任务数 | `src/executor/physical_operator.cppm:55` | `virtual size_t TaskletCount();` | 数据库-执行 |
| I-EXE-04 | 带底层类型的算子类型枚举 | `src/executor/physical_operator_type.cppm:23` | `export enum class PhysicalOperatorType : i8 {` | C++语法 |
| I-EXE-05 | 算子状态通过指针读上游输出 | `src/executor/operator_state.cppm:45` | `OperatorState *prev_op_state_{nullptr};` | 数据库-执行 |
| I-EXE-06 | 数据块数组是算子之间的传递单位 | `src/executor/operator_state.cppm:53` | `std::vector<std::unique_ptr<DataBlock>> data_block_array_{};` | 数据库-执行 |
| I-EXE-07 | 队列型数据源自带阻塞队列 | `src/executor/operator_state.cppm:494` | `BlockingQueue<std::shared_ptr<FragmentDataBase>> source_queue_` | 数据库-执行 |
| I-EXE-08 | 数据源用非阻塞出队取数据 | `src/executor/operator_state_impl.cpp:60` | `if (!source_queue_.TryDequeue(fragment_data_base)) {` | 并发 |
| I-EXE-09 | 入队失败表示下游已经够数，可以提前结束 | `src/executor/operator/physical_sink_impl.cpp:482` | `if (!next_fragment_queue->Enqueue(fragment_data)) {` | 数据库-执行 |
| I-EXE-10 | 根片段的汇是结果汇 | `src/executor/fragment_builder_impl.cpp:43` | `plan_fragment->SetSinkNode(query_context_ptr_, SinkType::kResult,` | 数据库-执行 |
| I-EXE-11 | 合并类算子处切分片段，父片段读本地队列 | `src/executor/fragment_builder_impl.cpp:231` | `current_fragment_ptr->SetSourceNode(query_context_ptr_, SourceType::kLocalQueue,` | 数据库-执行 |
| I-EXE-12 | 表扫描片段是并行流式类型 | `src/executor/fragment_builder_impl.cpp:307` | `current_fragment_ptr->SetFragmentType(FragmentType::kParallelStream);` | 数据库-执行 |
| I-EXE-13 | 连接与集合运算在片段构建器里未支持 | `src/executor/fragment_builder_impl.cpp:276` | `UnrecoverableError(fmt::format("Not support {}.", phys_op->GetName()));` | 数据库-执行 |
| I-EXE-14 | 物理计划入口按逻辑节点类型分派 | `src/executor/physical_planner_impl.cpp:153` | `PhysicalPlanner::BuildPhysicalOperator(const std::shared_ptr<LogicalNode>` | 数据库-执行 |
| I-EXE-15 | 只有多任务时才包一层合并算子 | `src/executor/physical_planner_impl.cpp:1102` | `if (knn_scan_op->TaskletCount() == 1) {` | 数据库-执行 |
| I-EXE-16 | 连接实际生成为嵌套循环连接 | `src/executor/physical_planner_impl.cpp:717` | `return std::make_unique<PhysicalNestedLoopJoin>(logical_operator->node_id(),` | 数据库-执行 |
| I-EXE-17 | 哈希连接的执行体为空 | `src/executor/operator/physical_hash_join_impl.cpp:30` | `bool PhysicalHashJoin::Execute(QueryContext *, OperatorState *) { return true; }` | 数据库-执行 |
| I-EXE-18 | 模板模板参数用来传入堆的比较器 | `src/executor/operator/physical_scan/physical_merge_knn_impl.cpp:83` | `template <typename DataType, template <typename, typename> typename C>` | 模板 |
| I-EXE-19 | 多个任务用原子自增领取待扫描的数据块 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:593` | `block_column_idx = knn_scan_shared_data->current_block_idx_++;` | 并发 |
| I-EXE-20 | 倒数排名融合（RRF）的打分公式：每一路结果按名次贡献 1 除以「常数加名次」 | `src/executor/operator/physical_fusion_impl.cpp:235` | `doc.fusion_score_ += 1.0F / (rank_constant + rank);` | 融合排序 |
| I-EXE-21 | 全文检索算子用结构化绑定接收结果 | `src/executor/operator/physical_match_impl.cpp:258` | `score_result, row_id_result] = ExecuteFTSearch(query_iterators, top_n_);` | 数据库-执行 |
| I-EXE-22 | 表扫描按事务时间戳取块内可见行范围 | `src/executor/operator/physical_scan/physical_table_scan_impl.cpp:144` | `GetBlockVisibleRange(*current_block_meta, begin_ts, commit_ts, *range_state);` | 事务 |
| I-EXE-23 | `[[unlikely]]` 分支提示 | `src/executor/operator/physical_scan/physical_table_scan_impl.cpp:138` | `if (current_block_meta == nullptr) [[unlikely]] {` | C++语法 |
| I-EXE-24 | 过滤算子用选择器对整块求值 | `src/executor/operator/physical_filter_impl.cpp:79` | `selector.Select(condition_, condition_state, input_data_block,` | 数据库-执行 |
| I-EXE-25 | 分组哈希表是 `FlatHashMap` 的别名 | `src/executor/aggregate_utils.cppm:33` | `export using GroupByHashTable = FlatHashMap<std::string,` | 数据库-执行 |
| I-EXE-26 | 表达式求值先向下转型再靠重载分派 | `src/executor/expression/expression_evaluator_impl.cpp:63` | `return Execute(std::static_pointer_cast<FunctionExpression>(expr), state,` | 数据库-执行 |
| I-SCH-01 | 三种片段类型的枚举 | `src/scheduler/fragment_context.cppm:37` | `export enum class FragmentType {` | 数据库-调度 |
| I-SCH-02 | 原子递减判断孩子片段是否全部完成 | `src/scheduler/fragment_context.cppm:154` | `u64 unfinished_child = unfinished_child_n_.fetch_sub(1);` | 并发 |
| I-SCH-03 | 并行度上限来自查询的 CPU 配额 | `src/scheduler/fragment_context_impl.cpp:486` | `i64 parallel_size = static_cast<i64>(query_context->cpu_number_limit());` | 数据库-调度 |
| I-SCH-04 | 相邻算子的状态首尾相连 | `src/scheduler/fragment_context_impl.cpp:511` | `operator_state->ConnectToPrevOutputOpState(prev_operator_output);` | 数据库-调度 |
| I-SCH-05 | 子片段的汇挂接父片段数据源的队列 | `src/scheduler/fragment_context_impl.cpp:528` | `emplace_back(&next_fragment_source_state->source_queue_);` | 数据库-调度 |
| I-SCH-06 | 任务数取并行度与可并行任务数里较小的一个 | `src/scheduler/fragment_context_impl.cpp:1218` | `std::min(parallel_count, (i64)(first_operator->TaskletCount()));` | 数据库-调度 |
| I-SCH-07 | 子片段完成后调度父片段 | `src/scheduler/fragment_context_impl.cpp:612` | `scheduler->ScheduleFragment(parent_plan_fragment);` | 数据库-调度 |
| I-SCH-08 | 任务队列的类型是阻塞队列 | `src/scheduler/task_scheduler.cppm:27` | `using FragmentTaskBlockQueue = BlockingQueue<FragmentTask *>;` | 并发 |
| I-SCH-09 | 用 `std::deque` 存放不可移动的原子变量 | `src/scheduler/task_scheduler.cppm:67` | `std::deque<std::atomic<u64>> worker_workloads_{};` | 并发 |
| I-SCH-10 | 工作线程数受核数与配置限制 | `src/scheduler/task_scheduler_impl.cpp:63` | `worker_count_ = std::min(cpu_count, config_cpu_limit);` | 数据库-调度 |
| I-SCH-11 | 工作线程绑核及其系统调用 | `src/scheduler/task_scheduler_impl.cpp:83` | `ThreadUtil::pin(*worker_thread, cpu_id);`，实现在 `src/common/utility/threadutil_impl.cpp:93` 的 `pthread_setaffinity_np`。 | 并发 |
| I-SCH-12 | 用一个终止任务让工作线程退出 | `src/scheduler/task_scheduler_impl.cpp:98` | `terminate_task = std::make_unique<FragmentTask>(true);` | 并发 |
| I-SCH-13 | 暂时没有输入的任务退出工作循环 | `src/scheduler/task_scheduler_impl.cpp:266` | `} else if (fragment_task->QuitFromWorkerLoop()) {` | 数据库-调度 |
| I-SCH-14 | `std::function` 包装递归的 lambda | `src/scheduler/task_scheduler_impl.cpp:285` | `std::function<void(PlanFragment *)> TraverseFragmentTree =` | C++语法 |
| I-SCH-15 | 任务状态枚举 | `src/scheduler/fragment_task.cppm:26` | `export enum class FragmentTaskStatus : i8 {` | 数据库-调度 |
| I-SCH-16 | 任务内倒序执行算子链 | `src/scheduler/fragment_task_impl.cpp:79` | `for (i64 op_idx = operator_count_ - 1; op_idx >= 0; --op_idx) {` | 数据库-执行 |
| I-SCH-17 | 用 `DeferFn` 在作用域结束时停止算子计时 | `src/scheduler/fragment_task_impl.cpp:81` | `DeferFn defer_fn([&]() { profiler.StopOperator(operator_states_[op_idx].get());` | RAII |
| I-SCH-18 | 用 `void *` 加 `reinterpret_cast` 打破模块分区之间的循环依赖 | `src/scheduler/fragment_task_impl.cpp:191` | `return reinterpret_cast<FragmentContext *>(fragment_context_); }` | 模块 |
| I-MAIN-01 | 事务挂在会话对象上 | `src/main/session.cppm:69` | `std::shared_ptr<NewTxn> new_txn_{};` | 事务 |
| I-MAIN-02 | 读写锁保护会话表 | `src/main/session_manager.cppm:78` | `std::shared_lock<std::shared_mutex> r_locker(rw_locker_);` | 并发 |
| I-MAIN-03 | 以奇异递归模板模式（CRTP，即派生类把自己作为模板实参传给基类）继承单例 | `src/main/infinity_context.cppm:34` | `export class InfinityContext : public Singleton<InfinityContext> {` | 模板 |
| I-MAIN-04 | 第一阶段初始化的末尾先切到管理角色 | `src/main/infinity_context_impl.cpp:73` | `Status change_result = ChangeServerRole(NodeRole::kAdmin);` | 集群 |
| I-MAIN-05 | 离开管理角色时才创建调度器 | `src/main/infinity_context_impl.cpp:224` | `task_scheduler_ = std::make_unique<TaskScheduler>(config_.get());` | 数据库-调度 |
| I-MAIN-06 | 用 `std::function` 回调注入各服务的启停函数 | `src/main/infinity_context_impl.cpp:516` | `void InfinityContext::AddThriftServerFn(std::function<void()> start_func,` | C++语法 |
| I-MAIN-07 | TOML 配置解析 | `src/main/config_impl.cpp:667` | `config_toml = toml::parse_file(*config_path);` | 配置与日志 |
| I-MAIN-08 | spdlog 滚动文件输出 | `src/main/logger_impl.cpp:34` | `std::make_shared<spdlog::sinks::rotating_file_sink_mt>(` | 配置与日志 |
| I-MAIN-09 | 用 `sigaction` 注册信号处理函数 | `src/bin/infinity_main.cpp:191` | `sig_action.sa_sigaction = SignalHandler;` | 操作系统接口 |
| I-MAIN-10 | 关停线程等待信号唤醒 | `src/bin/infinity_main.cpp:124` | `server_cv.wait(lock, [&] { return !server_running; });` | 并发 |
| I-MAIN-11 | 用 CLI11 解析命令行 | `src/bin/infinity_main.cpp:252` | `app.add_option("-f,--config", *config_path,` | 配置与日志 |
| I-MAIN-12 | 未捕获异常时的终止处理函数 | `src/bin/infinity_main.cpp:283` | `std::set_terminate(TerminateHandler);` | 异常 |
| I-MAIN-13 | 查询阶段枚举，供剖析器计时 | `src/main/profiler.cppm:70` | `export enum class QueryPhase : i8 {` | 配置与日志 |
| I-MAIN-14 | CPU 配额是原子计数 | `src/main/resource_manager.cppm:60` | `std::atomic_uint64_t total_cpu_count_;` | 并发 |
| I-NET-01 | 请求处理类实现 Thrift 生成的接口类 | `src/network/infinity_thrift_service.cppm:63` | `class InfinityThriftService final : public infinity_thrift_rpc::` | 网络协议 |
| I-NET-02 | 连接请求创建远程会话 | `src/network/infinity_thrift_service_impl.cpp:157` | `auto infinity = Infinity::RemoteConnect();` | 网络协议 |
| I-NET-03 | 握手时校验客户端版本号 | `src/network/infinity_thrift_service_impl.cpp:136` | `if (request_client_version != current_version_index_) {`；Python 端是 `python/infinity_sdk/infinity/remote_thrift/client.py:222` 的 `client_version=37`。 | 网络协议 |
| I-NET-04 | 接口定义文件里的服务方法 | `thrift/infinity.thrift:892` | `SelectResponse Select(1:SelectRequest request),` | 网络协议 |
| I-NET-05 | Thrift 代码生成参数 | `tools/generate_rpc_code.py:54` | `--gen cpp:no_skeleton {infinity_thrift_file}` | 生成代码 |
| I-NET-06 | 原子变量的等待接口用于服务关停 | `src/network/thrift_server_impl.cpp:147` | `status_.wait(ThriftServerStatus::kStopping);` | 并发 |
| I-NET-07 | PG 消息类型用字符值做枚举 | `src/network/pg_message.cppm:55` | `kSimpleQueryCommand = 'Q',` | 网络协议 |
| I-NET-08 | PG 启动包里的 SSL 请求码 | `src/network/pg_protocol_handler_impl.cpp:30` | `constexpr u32 SSL_MESSAGE_VERSION = 80877103u;` | 网络协议 |
| I-NET-09 | PG 消息的长度字段包含自身的 4 个字节 | `src/network/pg_protocol_handler_impl.cpp:79` | `buffer_reader_.read_value_u32() - LENGTH_FIELD_SIZE;` | 网络协议 |
| I-NET-10 | Boost.Asio 同步读套接字 | `src/network/buffer_reader_impl.cpp:159` | `bytes_read = boost::asio::read(*socket_,` | 网络协议 |
| I-NET-11 | 主机字节序转网络字节序 | `src/network/buffer_writer_impl.cpp:102` | `u32 network_value = htonl(host_value);` | 网络协议 |
| I-NET-12 | 每个 PG 连接一个分离的线程 | `src/network/pg_server_impl.cpp:106` | `connection_thread.detach();` | 并发 |
| I-NET-13 | HTTP 接口是请求处理类的子类 | `src/network/http_server_impl.cpp:240` | `class ListDatabaseHandler final : public HttpRequestHandler {` | 网络协议 |
| I-NET-14 | HTTP 路由注册 | `src/network/http_server_impl.cpp:4260` | `router->route("GET", "/databases", std::make_shared<ListDatabaseHandler>());` | 网络协议 |
| I-NET-15 | 在模块里给第三方类型起别名并导出 | `src/common/third_party.cppm:404` | `export using HttpRequestHandler = oatpp::web::server::HttpRequestHandler;` | 模块 |
| I-NET-16 | Python 的 HTTP 客户端 | `python/infinity_sdk/infinity/infinity_http.py:193` | `response = requests.get(url, headers=header, json=payload)` | 网络协议 |
| I-NET-17 | 旧的嵌入式绑定使用 nanobind，现已停用 | `src/embedded_infinity_ext.cpp.deprecate:1` | `#include <nanobind/nanobind.h>` | 语言绑定 |
| I-CLU-01 | 集群角色枚举 | `src/parser/statement/admin_statement.h:62` | `enum class NodeRole { kAdmin, kStandalone, kLeader, kFollower, kLearner,` | 集群 |
| I-CLU-02 | 心跳线程用带超时的条件变量等待 | `src/main/cluster_manager_leader_impl.cpp:69` | `hb_cv_.wait_for(hb_lock, hb_interval, [&] { return !this->hb_running_; });` | 并发 |
| I-CLU-03 | 主节点判定其他节点超时 | `src/main/cluster_manager_leader_impl.cpp:87` | `if (other_node_update_ts + 4 < this_node_update_ts) {` | 集群 |
| I-CLU-04 | 向从节点同步发送日志，向学习节点异步发送日志 | `src/main/cluster_manager_leader_impl.cpp:444` | `SendLogs(follower_name, follower_clients[idx], logs_to_sync_, true, false);`；学习节点在第 455 行，第四个参数是 `false`。 | 集群 |
| I-CLU-05 | 预写日志刷盘后触发复制 | `src/storage/wal/wal_manager_impl.cpp:356` | `cluster_manager->SyncLogs();` | 集群 |
| I-CLU-06 | 从节点定期生成心跳任务 | `src/main/cluster_manager_reader_impl.cpp:196` | `hb_task = std::make_shared<HeartBeatPeerTask>(this_node_name,` | 集群 |
| I-CLU-07 | 节点间客户端的后台线程批量取任务 | `src/network/peer_thrift_client_impl.cpp:137` | `peer_task_queue_.DequeueBulk(peer_tasks);` | 集群 |
| I-CLU-08 | 从节点把收到的日志写入本地预写日志 | `src/network/peer_server_thrift_service_impl.cpp:157` | `FlushLogByReplication(request.log_entries, request.on_startup);` | 集群 |
| I-CLU-09 | 管理语句的静态分派入口 | `src/admin/admin_executor_impl.cpp:60` | `QueryResult AdminExecutor::Execute(QueryContext *query_context,` | 集群 |

阅读执行与入口代码时还发现两处疑似缺陷，它们没有经过运行验证，只作为阅读时的观察记录。第一处是 `src/common/utility/defer_op.cppm:29` 的移动构造函数 `DeferFn(DeferFn &&) : func_(std::exchange(func_, std::nullopt)) {}`，它用自己的成员初始化自己，没有使用被移动的对象。第二处是 `src/main/session.cppm:56` 的 `void IncreaseRollbackedTxnCount() { ++committed_txn_count_; }`，回滚计数被加到了提交计数上。

### 6.4 存储布局、元数据、事务、预写日志与缓冲

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-STO-01 | 数据层级与容量：一个块默认 8192 行，一个段是 1024 个块 | `src/common/default_values.cppm:69` | `constexpr size_t DEFAULT_SEGMENT_CAPACITY = 1024 * 8192;` | 存储布局 |
| I-STO-02 | 追加时由段内偏移右移得到块号 | `src/storage/new_txn/new_txn_data_impl.cpp:1869` | `BlockID block_id = range.first.segment_offset_ >> BLOCK_OFFSET_SHIFT;` | 存储布局 |
| I-STO-03 | 段写满就封存 | `src/storage/new_txn/new_txn_data_impl.cpp:1921` | `range.first.segment_offset_ + range.second == DEFAULT_SEGMENT_CAPACITY` | 存储布局 |
| I-STO-04 | 块目录按库、表、段、块分层 | `src/storage/catalog/meta/block_meta_impl.cpp:215` | `fmt::format("db_{}/tbl_{}/seg_{}/blk_{}", table_meta.db_id_str()` | 存储布局 |
| I-STO-05 | 列式存储：每列一个定长文件 | `src/storage/catalog/meta/column_meta_impl.cpp:56` | `std::make_shared<std::string>(fmt::format("{}.col", column_id));` | 存储布局 |
| I-STO-06 | 变长列另有外置文件 | `src/storage/catalog/meta/column_meta_impl.cpp:78` | `std::make_shared<std::string>(fmt::format("col_{}_out", column_id));` | 存储布局 |
| I-STO-07 | 列文件以魔数开头 | `src/storage/buffer/file_worker/data_file_worker_impl.cpp:121` | `u64 magic_number = 0x00dd3344;` | 存储布局 |
| I-STO-08 | 列文件尾部存空值位图，每行一位 | `src/storage/new_txn/new_txn_data_impl.cpp:983` | `size_t null_size = (DEFAULT_VECTOR_SIZE + 7) / 8;` | 存储布局 |
| I-STO-09 | 13 字节以内的字符串内联存放，用长度判断 | `src/parser/type/complex/varchar.h:53` | `inline bool IsInlined() const { return length_ <= VARCHAR_INLINE_LENGTH; }` | 存储布局 |
| I-STO-10 | 变长缓冲用前缀和把逻辑偏移映射到分片 | `src/storage/column_vector/var_buffer_impl.cpp:35` | `size_t offset = buffer_size_prefix_sum_.back();` | 内存管理 |
| I-STO-11 | 列向量的类型（平铺、常量等） | `src/storage/column_vector/column_vector.cppm:52` | `kConstant,      // All vector has same type and value` | 存储布局 |
| I-STO-12 | 列向量的空值位图与原子尾指针 | `src/storage/column_vector/column_vector.cppm:79` | `std::shared_ptr<Bitmask> nulls_ptr_{nullptr};`；同文件第 93 行是 `std::atomic<size_t> tail_index_{0};`。 | 存储布局 |
| I-STO-13 | 选择向量是 `u16` 行号数组 | `src/storage/column_vector/selection.cppm:29` | `data_ = std::make_unique<u16[]>(count);` | 存储布局 |
| I-STO-14 | 一元运算模板用 `__restrict` 提示指针不重叠 | `src/storage/column_vector/operator/unary_operator.cppm:164` | `static void inline ExecuteFlat(const InputType *__restrict input_ptr,` | 性能 |
| I-STO-15 | 手写位运算清除空值位 | `src/storage/new_txn/new_txn_data_impl.cpp:1006` | `null_data[i / 8] &= ~(1u << (i % 8));` | 位运算 |
| I-STO-16 | 手工序列化函数：指针按引用传入并前移 | `src/parser/type/serialize.h:98` | `inline void WriteBufAdv(char *&buf, const T &value) {` | 序列化 |
| I-MVCC-01 | 每个块有一个版本文件 | `src/storage/catalog/meta/block_version.cppm:37` | `constexpr static std::string_view PATH = "version";` | 事务 |
| I-MVCC-02 | 删除时间戳按行存放，0 表示未删除 | `src/storage/catalog/meta/block_version.cppm:83` | `std::vector<TxnTimeStamp> deleted_{};` | 事务 |
| I-MVCC-03 | 可见行数：二分查找不晚于开始时间戳的创建记录 | `src/storage/catalog/meta/block_version_impl.cpp:94` | `std::upper_bound(created_.begin(), created_.end(), begin_ts,` | 事务 |
| I-MVCC-04 | 删除的可见性判定 | `src/storage/catalog/meta/block_version_impl.cpp:251` | `return deleted_[offset] != 0 && deleted_[offset] <= check_ts;` | 事务 |
| I-MVCC-05 | 同一行被重复删除时报写写冲突 | `src/storage/catalog/meta/block_version_impl.cpp:234` | `return Status::TxnWWConflict(fmt::format("Delete twice at offset: {}` | 事务 |
| I-MVCC-06 | 扫描时先取块的可见行上界 | `src/storage/catalog/new_catalog_static_impl.cpp:77` | `block_offset_end_ = block_version->GetRowCount(begin_ts_);` | 事务 |
| I-MVCC-07 | 删除写入版本文件 | `src/storage/new_txn/new_txn_data_impl.cpp:1043` | `status = block_version->Delete(block_offset, commit_ts);` | 事务 |
| I-MVCC-08 | 把缓冲区内存直接当作版本对象使用 | `src/storage/new_txn/new_txn_data_impl.cpp:955` | `reinterpret_cast<BlockVersion *>(buffer_handle.GetDataMut());` | 类型转换 |
| I-MVCC-09 | 元数据可见性：键值里存提交时间戳，与开始时间戳比较 | `src/storage/catalog/kv_utility_impl.cpp:49` | `if (segment_commit_ts > begin_ts and segment_commit_ts != std::numeric_limits` | 元数据 |
| I-MVCC-10 | 同名表有多个版本，取最大的可见版本 | `src/storage/catalog/meta/db_meta_impl.cpp:186` | `if (commit_ts <= txn_begin_ts_ && commit_ts > max_commit_ts) {` | 元数据 |
| I-MVCC-11 | `const` 成员函数里要加锁，所以锁声明为 `mutable` | `src/storage/catalog/meta/block_version.cppm:80` | `mutable std::shared_mutex rw_mutex_{};` | 并发 |
| I-TXN-01 | 开始时间戳是当前时间戳加 1 | `src/storage/new_txn/new_txn_manager_impl.cpp:113` | `TxnTimeStamp begin_ts = current_ts_ + 1;` | 事务 |
| I-TXN-02 | 写事务的提交时间戳每次加 2 | `src/storage/new_txn/new_txn_manager_impl.cpp:215` | `prepare_commit_ts_ += 2;` | 事务 |
| I-TXN-03 | 只读事务的提交时间戳不推进时钟 | `src/storage/new_txn/new_txn_manager_impl.cpp:202` | `TxnTimeStamp commit_ts = current_ts_ + 1;` | 事务 |
| I-TXN-04 | 事务状态枚举 | `src/storage/new_txn/txn_state.cppm:23` | `export enum class TxnState {` | 事务 |
| I-TXN-05 | 状态迁移带前置检查 | `src/storage/new_txn/new_txn_impl.cpp:2015` | `if (txn_context_ptr_->state_ != TxnState::kStarted) {` | 事务 |
| I-TXN-06 | 提交的第一步是冲突检测 | `src/storage/new_txn/new_txn_impl.cpp:2086` | `bool conflict = txn_mgr_->CheckConflict1(this, conflict_reason, retry_query);` | 事务 |
| I-TXN-07 | 冲突候选：排除在本事务开始前已经提交的事务 | `src/storage/new_txn/new_txn_manager_impl.cpp:787` | `if (other_kv_commit_ts < this_begin_ts` | 事务 |
| I-TXN-08 | 冲突规则示例：追加与同一张表上的建索引冲突 | `src/storage/new_txn/new_txn_impl.cpp:3354` | `if (create_index_txn_store->db_name_ == db_name && create_index_txn_store->` | 事务 |
| I-TXN-09 | 冲突规则示例：两个删除事务的行号有交集才冲突 | `src/storage/new_txn/new_txn_impl.cpp:4150` | `std::find_first_of(txn_store.row_ids_.begin(),` | 事务 |
| I-TXN-10 | 冲突检测函数按写集类型重载 | `src/storage/new_txn/new_txn_impl.cpp:3347` | `bool NewTxn::CheckConflictTxnStore(const AppendTxnStore &txn_store, NewTxn *previous_txn, std::string &cause, bool &retry_query) {` | 事务 |
| I-TXN-11 | 追加类事务排队分配行号 | `src/storage/new_txn/new_txn_impl.cpp:2103` | `auto txn_allocator_task = std::make_shared<TxnAllocatorTask>(this);` | 事务 |
| I-TXN-12 | 由事务写集生成日志项 | `src/storage/new_txn/new_txn_impl.cpp:2179` | `wal_entry_ = base_txn_store_->ToWalEntry(this->CommitTS());` | 事务 |
| I-TXN-13 | 按提交时间戳顺序成批送入日志队列 | `src/storage/new_txn/new_txn_manager_impl.cpp:318` | `wal_mgr_->SubmitTxn(txn_array);` | 事务 |
| I-TXN-14 | 下半部把待定键的值改写为提交时间戳 | `src/storage/new_txn/new_txn_impl.cpp:4606` | `kv_instance_->Put(meta_key, commit_ts_str);` | 事务 |
| I-TXN-15 | 下半部必须按时间戳顺序对外可见 | `src/storage/new_txn/new_txn_manager_impl.cpp:449` | `if (it_txn->GetTxnBottomDone() == false) {` | 事务 |
| I-TXN-16 | 最老的活跃开始时间戳，用于清理旧版本 | `src/storage/new_txn/new_txn_manager_impl.cpp:413` | `return begin_txn_map_.empty() ? current_ts_ + 1 : begin_txn_map_.begin()->first;` | 事务 |
| I-TXN-17 | 回滚时取一个只读时间戳作为中止时间 | `src/storage/new_txn/new_txn_impl.cpp:5184` | `abort_ts = txn_mgr_->GetReadCommitTS(this);` | 事务 |
| I-TXN-18 | 源码注释要求在管理器大锁之外更新缓存，避免锁顺序反转 | `src/storage/new_txn/new_txn_manager_impl.cpp:458` | `// Update catalog cache outside of locker_ to avoid lock-order-inversion` | 并发 |
| I-WAL-01 | 日志命令类型枚举 | `src/storage/wal/wal_entry.cppm:42` | `export enum class WalCommandType : i8 {` | WAL与恢复 |
| I-WAL-02 | 日志项头部含 CRC32 校验和 | `src/storage/wal/wal_entry.cppm:882` | `u32 checksum_{}; // crc32 of the entry, including the header and the` | WAL与恢复 |
| I-WAL-03 | 用结构体继承表示定长头加变长体 | `src/storage/wal/wal_entry.cppm:888` | `export struct WalEntry : WalEntryHeader {` | 序列化 |
| I-WAL-04 | 日志项头部直接按内存布局拷贝 | `src/storage/wal/wal_entry_impl.cpp:2195` | `std::memcpy(ptr, this, sizeof(WalEntryHeader));` | 序列化 |
| I-WAL-05 | 校验和字段先置 0 再计算 | `src/storage/wal/wal_entry_impl.cpp:2210` | `header->checksum_ = CRC32IEEE::makeCRC(reinterpret_cast<const unsigned char *>(` | WAL与恢复 |
| I-WAL-06 | 尾部 4 字节重复记录长度，读取时比对 | `src/storage/wal/wal_entry_impl.cpp:2233` | `const i32 size2 = ReadBuf<i32>(ptr + entry->size_ - sizeof(i32));` | WAL与恢复 |
| I-WAL-07 | 靠尾部长度实现从后往前读 | `src/storage/wal/wal_entry_impl.cpp:2450` | `const i32 entry_size = ReadBuf<i32>(buf_.data() + off_ - sizeof(i32));` | WAL与恢复 |
| I-WAL-08 | 多态命令的纯虚序列化接口 | `src/storage/wal/wal_entry.cppm:222` | `virtual void WriteAdv(char *&ptr) const = 0;` | 序列化 |
| I-WAL-09 | 组提交：一次取出一批事务，整批只同步一次 | `src/storage/wal/wal_manager_impl.cpp:264` | `new_wait_flush_.DequeueBulk(txn_batch);`；同步在第 350 行的 `wal_handle_->Sync()`，底层是 `src/storage/io/local_file_handle_impl.cpp:153` 的 `fsync(fd_)`。 | WAL与恢复 |
| I-WAL-10 | 刷盘选项成员当前没有被使用 | `src/storage/wal/wal_manager.cppm:142` | `[[maybe_unused]] FlushOptionType flush_option_{FlushOptionType::kOnlyWrite};` | WAL与恢复 |
| I-WAL-11 | 落盘之后才交给下半部线程 | `src/storage/wal/wal_manager_impl.cpp:361` | `bottom_executor_->Submit(txn);` | WAL与恢复 |
| I-WAL-12 | 下半部按表号哈希分配线程，同一张表保序 | `src/storage/wal/bottom_executor_impl.cpp:76` | `size_t idx = checksum % txn_queues_.size();` | 并发 |
| I-WAL-13 | 检查点或超过阈值时切换日志文件 | `src/storage/wal/wal_manager_impl.cpp:305` | `this->SwapWalFile(max_commit_ts_, true);` | WAL与恢复 |
| I-WAL-14 | 旧日志文件名带最大提交时间戳 | `src/storage/wal/log_file_impl.cpp:89` | `return fmt::format("{}.{}", std::string(WAL_FILE_PREFIX), max_commit_ts);` | WAL与恢复 |
| I-WAL-15 | 日志文件大小阈值默认 1GB | `src/common/default_values.cppm:118` | `DEFAULT_WAL_FILE_SIZE_THRESHOLD = 1 * 1024l * 1024l * 1024l;` | WAL与恢复 |
| I-WAL-16 | 恢复第一阶段：倒序找最近的检查点 | `src/storage/wal/wal_manager_impl.cpp:649` | `if (wal_entry->IsCheckPoint(checkpoint_cmd)) {` | WAL与恢复 |
| I-WAL-17 | 只重放检查点之后提交的日志项 | `src/storage/wal/wal_manager_impl.cpp:673` | `if (wal_entry->commit_ts_ > max_checkpoint_ts) {` | WAL与恢复 |
| I-WAL-18 | 每条日志开一个重放事务 | `src/storage/wal/wal_manager_impl.cpp:725` | `std::unique_ptr<NewTxn> replay_txn = txn_mgr->BeginReplayTxn(replay_entry);` | WAL与恢复 |
| I-WAL-19 | 启动时读取待重放的日志项 | `src/storage/storage_impl.cpp:303` | `auto [max_txn_id, system_start_ts, max_checkpoint_ts] = wal_mgr_->` | WAL与恢复 |
| I-WAL-20 | 重放之后立刻做一次检查点 | `src/storage/storage_impl.cpp:418` | `status = new_txn->Checkpoint(wal_mgr_->LastCheckpointTS(), true);` | WAL与恢复 |
| I-WAL-21 | 距上次检查点太近时跳过 | `src/storage/new_txn/new_txn_impl.cpp:1769` | `if (last_ckp_ts > 0 and last_ckp_ts + 2 >= checkpoint_ts) {` | WAL与恢复 |
| I-WAL-22 | 检查点只刷有改动的块 | `src/storage/new_txn/new_txn_data_impl.cpp:1471` | `block_lock->checkpoint_ts_ < std::min(option.checkpoint_ts_,` | WAL与恢复 |
| I-WAL-23 | 版本文件落盘时丢弃晚于检查点的记录 | `src/storage/catalog/meta/block_version_impl.cpp:112` | `created_[create_size - 1].create_ts_ > checkpoint_ts) {` | WAL与恢复 |
| I-WAL-24 | 检查点的最后一步是刷 RocksDB 内存表 | `src/storage/new_txn/new_txn_impl.cpp:1819` | `status = txn_mgr_->kv_store()->Flush();` | WAL与恢复 |
| I-WAL-25 | 检查点默认间隔 30 秒 | `src/common/default_values.cppm:123` | `constexpr i64 DEFAULT_CHECKPOINT_INTERVAL_SEC = 30;` | 后台任务 |
| I-WAL-26 | 用 `DeferFn` 复位检查点标志 | `src/storage/new_txn/new_txn_impl.cpp:1782` | `DeferFn defer([&] { wal_manager->UnsetCheckpoint(); });` | RAII |
| I-KV-01 | 使用 RocksDB 的事务型数据库 | `src/storage/catalog/kv_store_impl.cpp:321` | `rocksdb::TransactionDB::Open(options_, txn_db_options_, db_path_,` | 元数据 |
| I-KV-02 | 关闭 RocksDB 自身的预写日志，持久性由 Infinity 自己的日志负责 | `src/storage/catalog/kv_store_impl.cpp:311` | `write_options_.disableWAL = true;` | 元数据 |
| I-KV-03 | 每个事务拿一个 RocksDB 快照 | `src/storage/catalog/kv_store_impl.cpp:437` | `kv_instance->read_options_.snapshot = kv_instance->transaction_->GetSnapshot();` | 元数据 |
| I-KV-04 | 注册合并算子，把字符串当整数相加 | `src/storage/catalog/kv_store_impl.cpp:308` | `options_.merge_operator = String2UInt64AddOperator::Create();`；实现在 `src/storage/common/rocksdb_merge_operator_impl.cpp:41`。 | 元数据 |
| I-KV-05 | 迭代器前缀扫描 | `src/storage/catalog/meta/segment_meta_impl.cpp:89` | `while (iter->Valid() && iter->Key().starts_with(block_id_prefix)) {` | 元数据 |
| I-KV-06 | 用备份引擎做元数据备份 | `src/storage/catalog/kv_store_impl.cpp:406` | `rocksdb::IOStatus io_status = backup_engine->CreateNewBackup(transaction_db_);` | 元数据 |
| I-KV-07 | 继承第三方回调接口：对象存储模式下监听刷写并上传文件 | `src/storage/catalog/kv_store_impl.cpp:214` | `class FlushListener : public rocksdb::EventListener {` | 元数据 |
| I-KV-08 | 管理模式下只读打开元数据库 | `src/storage/storage_impl.cpp:159` | `Status init_ro_status = kv_store_->InitReadOnly(config_ptr_->CatalogDir());` | 元数据 |
| I-KV-09 | 表名键的格式：前缀、库号、表名、时间戳 | `src/storage/common/kv_code_impl.cpp:46` | `return fmt::format("catalog\|tbl\|{}\|{}\|{}", db_id, table_name, ts);` | 元数据 |
| I-KV-10 | 块内列属性键 | `src/storage/common/kv_code_impl.cpp:158` | `return fmt::format("blk_col\|{}\|{}\|{}\|{}\|{}\|{}", db_id, table_id, segment_id,` | 元数据 |
| I-KV-11 | 索引分块键 | `src/storage/common/kv_code_impl.cpp:95` | `return fmt::format("idx_chunk\|{}\|{}\|{}\|{}\|{}", db_id, table_id, index_id,` | 元数据 |
| I-KV-12 | 删除先记一个 drop 键，由清理任务回收 | `src/storage/common/kv_code_impl.cpp:258` | `return fmt::format("drop\|seg\|{}/{}/{}", db_id_str, table_id_str, segment_id);` | 元数据 |
| I-KV-13 | 各类编号是键值存储里的自增计数器 | `src/storage/new_txn/new_txn_impl.cpp:2918` | `return kv_instance_->Put(id_name.data(), id_str);` | 元数据 |
| I-KV-14 | 元数据缓存淘汰最久未用的项 | `src/storage/catalog/meta_cache_impl.cpp:621` | `while (lru_.size() > capacity_) {` | 元数据 |
| I-KV-15 | 裸指针迭代器在析构函数里释放 | `src/storage/catalog/kv_store_impl.cpp:34` | `KVIterator::~KVIterator() { delete iterator_; }` | RAII |
| I-BUF-01 | 缓冲对象状态枚举 | `src/storage/buffer/buffer_obj.cppm:28` | `export enum class BufferStatus {` | 缓冲 |
| I-BUF-02 | 重新加载时把对象移出回收队列 | `src/storage/buffer/buffer_obj_impl.cpp:104` | `if (!buffer_mgr_->RemoveFromGCQueue(this)) {` | 缓冲 |
| I-BUF-03 | 加载前向管理器申请内存 | `src/storage/buffer/buffer_obj_impl.cpp:121` | `bool free_success = buffer_mgr_->RequestSpace(buffer_size);` | 缓冲 |
| I-BUF-04 | 内存不足时轮转各分片做淘汰 | `src/storage/buffer/buffer_manager_impl.cpp:259` | `freed_space += lru_caches_[round_robin_].RequestSpace(need_size);` | 缓冲 |
| I-BUF-05 | 最近最少使用队列是链表加哈希表 | `src/storage/buffer/buffer_manager_impl.cpp:77` | `gc_map_[buffer_obj] = --gc_list_.end();` | 缓冲 |
| I-BUF-06 | 按对象号取模选分片 | `src/storage/buffer/buffer_manager_impl.cpp:352` | `return id % lru_caches_.size();` | 缓冲 |
| I-BUF-07 | 淘汰未落盘的对象时溢写到临时文件 | `src/storage/buffer/buffer_obj_impl.cpp:207` | `bool all_save = file_worker_->WriteToFile(true);` | 缓冲 |
| I-BUF-08 | 内存紧张且发生溢写时触发检查点 | `src/storage/buffer/buffer_obj_impl.cpp:150` | `auto checkpoint_task = std::make_shared<NewCheckpointTask>(wal_size);` | 缓冲 |
| I-BUF-09 | 淘汰路径用延迟加锁再尝试加锁，拿不到锁就跳过 | `src/storage/buffer/buffer_obj_impl.cpp:183` | `std::unique_lock<std::mutex> locker(w_locker_, std::defer_lock);` | 并发 |
| I-BUF-10 | 缓冲对象禁用拷贝 | `src/storage/buffer/buffer_obj.cppm:89` | `BufferObj(const BufferObj &) = delete;` | 移动语义 |
| I-BUF-11 | 句柄的移动构造接管指针，拷贝构造把引用计数加一 | `src/storage/buffer/buffer_handle_impl.cpp:46` | `BufferHandle::BufferHandle(BufferHandle &&other) : buffer_obj_(other.buffer_obj_)` | 移动语义 |
| I-BUF-12 | 析构函数隐含 `noexcept`，所以在里面捕获异常 | `src/storage/buffer/buffer_handle_impl.cpp:67` | `// A destructor is implicitly noexcept: an exception escaping here would call` | 异常 |
| I-BUF-13 | 文件读写由子类实现的虚函数完成（模板方法模式） | `src/storage/buffer/file_worker/file_worker.cppm:86` | `virtual bool WriteToFileImpl(bool to_spill, bool &prepare_success,` | 缓冲 |
| I-BUF-14 | 写满的块转为只读内存映射 | `src/storage/new_txn/new_txn_data_impl.cpp:2281` | `bool to_mmap = row_cnt >= block_meta.block_capacity();` | 缓冲 |
| I-BUF-15 | 对象里的一段单独做内存映射 | `src/storage/buffer/file_worker/file_worker_impl.cpp:322` | `int ret = VirtualStore::MmapFilePart(read_path, obj_addr_.part_offset_,` | 文件IO |
| I-IO-01 | 先写临时文件再并入对象 | `src/storage/buffer/file_worker/file_worker_impl.cpp:170` | `persistence_manager_->Persist(write_path, tmp_write_path);` | 文件IO |
| I-IO-02 | 对象内按 8 字节对齐，用位运算向上取整 | `src/storage/persistence/persistence_manager_impl.cpp:178` | `(current_object_size_ + ObjAlignment - 1) & ~(ObjAlignment - 1);` | 位运算 |
| I-IO-03 | 对象地址由键、偏移、长度组成 | `src/storage/persistence/persistence_manager_impl.cpp:179` | `ObjAddr obj_addr(current_object_key_, current_object_size_, src_size);` | 存储布局 |
| I-IO-04 | 对象带引用计数 | `src/storage/persistence/obj_status.cppm:44` | `size_t ref_count_{}; // the number of user (R and W) of some part of this object` | 内存管理 |
| I-IO-05 | 远端后端是 MinIO 客户端 | `src/storage/io/virtual_store_impl.cpp:555` | `s3_client_ = std::make_unique<S3ClientMinio>(URL, HTTPS,` | 文件IO |
| I-IO-06 | 用 POSIX `open` 以追加模式打开文件 | `src/storage/io/virtual_store_impl.cpp:131` | `fd = open(path.c_str(), O_RDWR \| O_CREAT \| O_APPEND, 0666);` | 文件IO |
| I-BG-01 | 压缩的触发条件：同一层不足 M 个段不合并，M 默认是 4 | `src/storage/compaction/new_compaction_alg_impl.cpp:64` | `if (segment_layer.size() < config_.m_) {`；常量在 `src/common/default_values.cppm:190`。 | 后台任务 |
| I-BG-02 | 合并结果不超过一个段的容量 | `src/storage/compaction/new_compaction_alg_impl.cpp:74` | `if (total_row_cnt > segment_capacity_) {` | 后台任务 |
| I-BG-03 | 未封存的段不参与压缩 | `src/storage/bg_task/compaction_process_impl.cpp:184` | `segment_ids.erase(std::remove(segment_ids.begin(), segment_ids.end(),` | 后台任务 |
| I-BG-04 | 段封存时投递内存索引转储任务 | `src/storage/new_txn/new_txn_data_impl.cpp:1930` | `dump_index_processor->Submit(dump_index_task);` | 后台任务 |
| I-BG-05 | 内存索引超过限额时提议转储 | `src/storage/tracer/memindex_tracer.cppm:114` | `if (cur_index_memory_ > index_memory_limit_ + proposed_dump_size_) {` | 后台任务 |
| I-BG-06 | 周期触发线程用带超时的条件变量等待 | `src/storage/bg_task/periodic_trigger_thread_impl.cpp:53` | `cv_.wait_for(lock, sleep_time, [this] { return !running_; });` | 并发 |
| I-BG-07 | 向队列投递空指针来停止后台线程 | `src/storage/wal/bottom_executor_impl.cpp:65` | `txn_queues_[i]->Enqueue(nullptr);` | 并发 |
| I-BG-08 | 导入先写临时目录再改名 | `src/storage/new_txn/new_txn_data_impl.cpp:212` | `std::string import_tmp_dir = "import" + std::to_string(TxnID());` | 存储布局 |
| I-BG-09 | 快照信息的类层次 | `src/storage/common/snapshot_info.cppm:120` | `export struct TableSnapshotInfo : public SnapshotInfo {` | 备份 |

### 6.5 向量索引、量化、稀疏检索、全文检索、二级索引、融合排序与 SIMD

SIMD 的编号接着第 4.7 节的 I-SIMD-07 往下排。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-IDX-01 | HNSW 三个模板参数（存储策略、标签、是否持有内存） | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:51` | `export template <typename VecStoreType, typename LabelType, bool OwnMem>` | 模板与泛型 |
| I-IDX-02 | 第 0 层最大度 2M，高层 M | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:69` | `GetMmax(size_t M) { return {2 * M, M}; }` | 算法-向量索引 |
| I-IDX-03 | 层数随机生成（指数分布取整） | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:111` | `double r = -std::log(r1) * mult_;` | 算法-向量索引 |
| I-IDX-04 | 层数归一化因子 1/ln M | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:508` | `this->mult_ = 1 / std::log(1.0 * M);` | 算法-向量索引 |
| I-IDX-05 | 线程局部随机数引擎 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:108` | `static thread_local std::mt19937 generator;` | 并发 |
| I-IDX-06 | SearchLayer 的候选堆 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:65` | `using DistHeap = std::priority_queue<PDV, std::vector<PDV>, CMP>;` | 算法-向量索引 |
| I-IDX-07 | SearchLayer 的定长结果堆 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:129` | `HeapResultHandler<CompareMax<DistanceType, VertexType>>,` | 算法-向量索引 |
| I-IDX-08 | 搜索终止条件（候选最近者比结果最远者还远） | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:172` | `-minus_c_dist > result_handler.GetDistance0(0)` | 算法-向量索引 |
| I-IDX-09 | 访问标记是每次搜索新建的位向量 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:166` | `std::vector<bool> visited(cur_vec_num, false);` | 算法-向量索引 |
| I-IDX-10 | 展开邻居前分批预取向量 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:185` | `data_store_.PrefetchVec(neighbors_p[prefetch_start++]);` | 内存与对齐 |
| I-IDX-11 | 预取步长按 L1 缓存除以向量字节数 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:76` | `L1_CACHE_SIZE / data_store_.vec_store_meta().GetVecSizeInBytes()` | 内存与对齐 |
| I-IDX-12 | 过滤在入结果堆时判断，图遍历不受影响 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:136` | `if (filter(this->GetLabel(add_v))) {` | 算法-向量索引 |
| I-IDX-13 | 邻居裁剪启发式 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:248` | `if (cr_dist < c_dist) {` | 算法-向量索引 |
| I-IDX-14 | 反向连边超度时重新裁剪 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:287` | `SelectNeighborsHeuristic(std::move(candidates), Mmax, n_neighbors_p` | 算法-向量索引 |
| I-IDX-15 | 插入时对顶点加独占锁 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:391` | `lock = data_store_.UniqueLock(vertex_i);` | 并发 |
| I-IDX-16 | 是否加共享锁由编译期常量决定 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:177` | `if constexpr (WithLock && OwnMem) {` | 并发 |
| I-IDX-17 | 每顶点一把读写锁的数组 | `src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:627` | `vertex_mutex_ = std::make_unique<std::shared_mutex[]>(chunk_size);` | 并发 |
| I-IDX-18 | 入口点与最高层由互斥锁保护更新 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:118` | `TryUpdateEnterPoint(i32 layer, VertexType vertex_i) {` | 并发 |
| I-IDX-19 | ef 参数，缺省时等于 k | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:315` | `size_t ef = option.ef_;` | 算法-向量索引 |
| I-IDX-20 | 从最高层逐层贪心下降 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:325` | `ep = SearchLayerNearest<WithLock>(ep, query, kInvalidVertex, cur_layer);` | 算法-向量索引 |
| I-IDX-21 | 顶点记录用柔性数组存邻居 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:35` | `VertexType neighbors_[];` | 内存与对齐 |
| I-IDX-22 | 第 0 层定长记录大小 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:45` | `level0_size_(sizeof(VertexL0) + sizeof(VertexType) * Mmax0)` | 内存与对齐 |
| I-IDX-23 | 按偏移把字节缓冲解释成顶点 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:245` | `graph_.get() + vertex_i * meta.level0_size()` | 内存与对齐 |
| I-IDX-24 | 高层邻居表按顶点单独分配 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:418` | `v->layers_p_ = new char[meta.levelx_size() * layer_n];` | 内存与对齐 |
| I-IDX-25 | 落盘时把指针字段改写成偏移 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:204` | `*reinterpret_cast<size_t *>(ptr) = offset;` | 内存与对齐 |
| I-IDX-26 | 只读视图把指针字段当偏移用 | `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:253` | `reinterpret_cast<std::uintptr_t>(layer_p) + (layer_i - 1)` | 内存与对齐 |
| I-IDX-27 | chunk 定位用移位与掩码 | `src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:382` | `inners_[vec_i >> chunk_shift_], vec_i & (chunk_size_ - 1)` | 算法-向量索引 |
| I-IDX-28 | 向量总数是原子变量 | `src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:399` | `std::atomic<size_t> cur_vec_num_;` | 并发 |
| I-IDX-29 | 存储类型打包距离策略 | `src/storage/knn_index/knn_hnsw/data_store/vec_store_type.cppm:87` | `std::conditional_t<LSG, PlainL2LSGDist<DataType>, PlainL2Dist<DataType>>` | 模板与泛型 |
| I-IDX-30 | 内积距离取负，统一成越小越近 | `src/storage/knn_index/knn_hnsw/dist_func_ip.cppm:99` | `return -SIMDFunc(v1, v2, dim); }` | 算法-向量索引 |
| I-IDX-31 | LSG 距离缩放 | `src/storage/knn_index/knn_hnsw/dist_func_lsg_wrapper.cppm:81` | `float k = std::pow(std::sqrt(gt1 * gt2), alpha_);` | 算法-向量索引 |
| I-IDX-32 | 所有 HNSW 实例化收进一个 variant | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:39` | `using AbstractHnsw = std::variant<std::unique_ptr<KnnHnsw<` | 模板与泛型 |
| I-IDX-33 | visit 内调用模板成员函数 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:125` | `res = index->template KnnSearch<Filter, WithLock>(` | 模板与泛型 |
| I-IDX-34 | 保存格式先写 M 和 ef_construction | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:94` | `file_handle.Append(&M_, sizeof(M_));` | 算法-向量索引 |
| I-IDX-35 | 从 mmap 指针零拷贝加载 | `src/storage/buffer/file_worker/hnsw_file_worker_impl.cpp:124` | `LoadFromPtr(static_cast<const char *>(ptr), size);` | 内存与对齐 |
| I-IDX-36 | mmap 系统调用 | `src/storage/io/virtual_store_impl.cpp:514` | `mmap(NULL, align_length, PROT_READ, MAP_SHARED, fd, align_offset);` | 内存与对齐 |
| I-IDX-37 | 内存索引类 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:314` | `export struct HnswIndexInMem : public BaseMemIndex {` | 算法-向量索引 |
| I-IDX-38 | 分桶并行构建 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:173` | `futs.emplace_back(thread_pool.push([&index, i1, i2](int id) {` | 并发 |
| I-IDX-39 | k-means 默认簇数 | `src/storage/knn_index/knn_ivf/kmeans_partition.cppm:97` | `static_cast<int>(sqrt(vector_count) * centroids_num_ratio)` | 算法-向量索引 |
| I-IDX-40 | k-means 默认迭代上限 | `src/storage/knn_index/knn_ivf/kmeans_partition.cppm:64` | `constexpr int default_iteration_max = 10;` | 算法-向量索引 |
| I-IDX-41 | 训练集过大时随机抽样 | `src/storage/knn_index/knn_ivf/kmeans_partition.cppm:134` | `RandomPermutatePartially(vector_count, training_data_num)` | 算法-向量索引 |
| I-IDX-42 | 空簇处理：分裂最大簇 | `src/storage/knn_index/knn_ivf/kmeans_partition.cppm:254` | `split the partition with the most vectors` | 算法-向量索引 |
| I-IDX-43 | 倒排列表存行偏移 | `src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:85` | `std::vector<SegmentOffset> embedding_segment_offsets_ = {};` | 算法-向量索引 |
| I-IDX-44 | nprobe 选簇 | `src/storage/knn_index/knn_ivf/ivf_index_storage.cpp:332` | `std::nth_element(nprobe_result.begin(), nprobe_result.begin() + nprobe` | 算法-向量索引 |
| I-IDX-45 | 内存 IVF 的训练触发阈值 | `src/storage/knn_index/knn_ivf/ivf_index_data_in_mem_impl.cpp:129` | `build_index_bar_embedding_num_ = std::ceil(mid * mid + 3);` | 算法-向量索引 |
| I-IDX-46 | 手写堆下沉 | `src/storage/knn_index/result_handler.cppm:64` | `inline void HeapifyDown(typename Compare::DistanceType *distance` | 算法-向量索引 |
| I-IDX-47 | 堆下标从 1 开始（指针减一） | `src/storage/knn_index/result_handler.cppm:118` | `auto distance = distance_ptr + q_id * top_k - 1;` | 算法-向量索引 |
| I-IDX-48 | 蓄水池式 top-k（容量满后划分） | `src/storage/knn_index/result_handler.cppm:469` | `bar = partition_median3(q_id_distance, q_id_id, capacity, top_k` | 算法-向量索引 |
| I-IDX-49 | 暴力 L2 用范数展开加矩阵乘 | `src/storage/knn_index/knn_flat/knn_flat_l2_blas.cppm:106` | `DistType dis = x_norms_[i] + y_norms_[j] - 2 * ip;` | 算法-向量索引 |
| I-IDX-50 | MergeKnn 逐行算距离并入堆 | `src/storage/knn_index/merge_knn.cppm:219` | `result_handler_->AddResult(i, dist, RowID(segment_id` | 算法-向量索引 |
| I-IDX-51 | 暴力扫描按位图跳过行 | `src/storage/knn_index/merge_knn.cppm:214` | `if (bitmask.IsTrue(j)) {` | 算法-向量索引 |
| I-IDX-52 | 位图过滤器 | `src/function/table/knn_filter.cppm:27` | `const final { return bitmask_.IsTrue(label); }` | 算法-向量索引 |
| I-IDX-53 | 追加过滤器（只挡未提交行） | `src/function/table/knn_filter.cppm:37` | `return segment_offset < max_segment_offset_; }` | 算法-向量索引 |
| I-IDX-54 | Vamana 入口点取 medoid | `src/storage/knn_index/knn_diskann/vamana_alg.cppm:153` | `start_ = CalculateEntryPoint(); // calculate medoid as enterpoint` | 算法-向量索引 |
| I-IDX-55 | RobustPrune 的遮挡判定 | `src/storage/knn_index/knn_diskann/vamana_alg.cppm:437` | `if (y > cur_alpha * x) {` | 算法-向量索引 |
| I-IDX-56 | Vamana 每节点互斥锁 | `src/storage/knn_index/knn_diskann/vamana_alg.cppm:47` | `locks_ = std::vector<std::mutex>(point_num);` | 并发 |
| I-IDX-57 | 磁盘束搜索入口 | `src/storage/knn_index/knn_diskann/pq_flash_index.cppm:257` | `void CachedBeamSearch(const VectorDataType *query1,` | 算法-向量索引 |
| I-IDX-58 | 对齐分配 | `src/storage/knn_index/knn_diskann/inner/diskann_utils.cppm:111` | `*ptr = std::aligned_alloc(align, size);` | 内存与对齐 |
| I-IDX-59 | EMVB 用 bitset 记录质心与查询 token 的命中 | `src/storage/knn_index/emvb/emvb_search_impl.cpp:54` | `std::vector<std::bitset<FIXED_QUERY_TOKEN_NUM>> centroid_q_token_sim(` | 算法-向量索引 |
| I-IDX-60 | PLAID 每 token 选前若干质心 | `src/storage/knn_index/plaid/plaid_index_impl.cpp:788` | `std::partial_sort(centroid_scores.begin(), centroid_scores.begin() + n_select` | 算法-向量索引 |
| I-IDX-61 | PLAID 用质心分数近似 MaxSim | `src/storage/knn_index/plaid/plaid_index_impl.cpp:1497` | `ms[q] = std::max(ms[q], *score_ptr);` | 算法-向量索引 |
| I-IDX-62 | 多向量结果收集器 | `src/storage/knn_index/multivector/multivector_result_handler.cppm:68` | `class MultiVectorResultHandler {` | 算法-向量索引 |
| I-IDX-63 | 暴力路径叠加删除位图 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:565` | `NewCatalog::SetBlockDeleteBitmask(*block_meta, begin_ts, commit_ts, bitmask);` | 算法-向量索引 |
| I-IDX-64 | 位图全真时不走位图过滤 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:620` | `use_bitmask = !bitmask.IsAllTrue();` | 算法-向量索引 |
| I-IDX-65 | 索引搜索传入位图过滤器 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:894` | `BitmaskFilter<SegmentOffset> filter(bitmask);` | 算法-向量索引 |
| I-IDX-66 | 查询参数解析 ef | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:882` | `search_option.ef_ = ef;` | 算法-向量索引 |
| I-IDX-67 | 负距离翻回相似度 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:943` | `d_ptr[i] = -d_ptr[i];` | 算法-向量索引 |
| I-IDX-68 | 张量检索调用 PLAID | `src/executor/operator/physical_scan/physical_match_tensor_scan_impl.cpp:606` | `plaid_index->SearchWithBitmask(reinterpret_cast<const f32 *>(` | 算法-向量索引 |
| I-QNT-01 | LVQ 每向量记录（scale、bias、缓存、编码） | `src/storage/knn_index/knn_hnsw/data_store/lvq_vec_store.cppm:38` | `CompressType compress_vec_[];` | 算法-量化 |
| I-QNT-02 | LVQ 步长 | `src/storage/knn_index/knn_hnsw/data_store/lvq_vec_store.cppm:147` | `DataType scale = (upper - lower) / max_bucket_idx_;` | 算法-量化 |
| I-QNT-03 | LVQ 编码（减均值后四舍五入） | `src/storage/knn_index/knn_hnsw/data_store/lvq_vec_store.cppm:154` | `std::floor((src[j] - mean_[j] - bias) * scale_inv + 0.5)` | 算法-量化 |
| I-QNT-04 | LVQ 局部缓存（一范数与二范数项） | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:120` | `return {norm1 * scale, norm2 * scale * scale};` | 算法-量化 |
| I-QNT-05 | LVQ 的 L2 距离只需一次整数内积 | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:189` | `2 * scale1 * scale2 * c1c2_ip + 2 * beta * norm1_scale_1` | 算法-量化 |
| I-QNT-06 | LVQ 优化时重算全局均值并重编码 | `src/storage/knn_index/knn_hnsw/data_store/lvq_vec_store.cppm:282` | `new_mean = this->mean_.exchange(std::move(new_mean));` | 算法-量化 |
| I-QNT-07 | RaBitQ 随机正交矩阵（Givens 旋转） | `src/storage/knn_index/knn_hnsw/data_store/rabitq_vec_store.cppm:50` | `DataType angle = 2 * std::numbers::pi * dist(gen);` | 算法-量化 |
| I-QNT-08 | RaBitQ 一比特编码 | `src/storage/knn_index/knn_hnsw/data_store/rabitq_vec_store.cppm:229` | `(1 << (d % align_size));` | 算法-量化 |
| I-QNT-09 | RaBitQ 距离还原 | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:252` | `RecoverL2DistanceSqr(ip_recover / base->error_, base->norm_` | 算法-量化 |
| I-QNT-10 | 就地压缩成 LVQ 并替换 variant | `src/storage/knn_index/knn_hnsw/hnsw_handler_impl.cpp:528` | `hnsw_ = std::move(*index).CompressToLVQ();` | 算法-量化 |
| I-QNT-11 | 残差等于向量减质心 | `src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:206` | `output_ptr[j] = embedding_data_ptr[j] - centroids_data_ptr[j];` | 算法-量化 |
| I-QNT-12 | SQ 档位数由位数决定（4 或 8） | `src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:293` | `const u32 range_parts = 1u << sq_bits_;` | 算法-量化 |
| I-QNT-13 | PQ 每子空间质心数 | `src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:306` | `expect_subspace_centroid_num_ = 1u << subspace_centroid_bits_;` | 算法-量化 |
| I-QNT-14 | PQ 查询内积表 | `src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:451` | `auto ip_table = std::make_unique_for_overwrite<f32[]>(` | 算法-量化 |
| I-QNT-15 | DiskANN 的 PQ 用 k-means++ 选初值 | `src/storage/knn_index/knn_diskann/diskann_partition_and_pq.cppm:180` | `KmeansppSelectingPivots(cur_data.get(), num_train, cur_chunk_size` | 算法-量化 |
| I-QNT-16 | OPQ 旋转矩阵由 SVD 求解 | `src/storage/knn_index/emvb/product_quantizer_impl.cpp:223` | `EMVBSVDSolve(this->dimension_, square_for_svd.get(), svd_u.get()` | 算法-量化 |
| I-QNT-17 | PLAID 残差按分位数分桶 | `src/storage/knn_index/plaid/plaid_quantizer_impl.cpp:157` | `bucket_cutoffs_[i - 1] = all_residuals[idx];` | 算法-量化 |
| I-SPA-01 | BMP 用第 k 大分数预热阈值 | `src/storage/knn_index/sparse/bmp_alg.cppm:93` | `threshold = std::max(threshold, query_score * posting.kth(topk));` | 算法-稀疏 |
| I-SPA-02 | 按 block 上界过滤 | `src/storage/knn_index/sparse/bmp_alg.cppm:99` | `if (upper_bounds[block_id] >= threshold) {` | 算法-稀疏 |
| I-SPA-03 | alpha 近似提前终止 | `src/storage/knn_index/sparse/bmp_alg.cppm:135` | `ub_score * options.alpha_ < min_score` | 算法-稀疏 |
| I-SPA-04 | beta 查询词项裁剪 | `src/storage/knn_index/sparse/bmp_alg.cppm:68` | `i32 terms_to_keep = std::ceil(query.nnz_ * options.beta_);` | 算法-稀疏 |
| I-SPA-05 | block-max 倒排的每块最大分 | `src/storage/knn_index/sparse/bmp_ivt.cppm:133` | `std::vector<DataType> max_scores_;` | 算法-稀疏 |
| I-SPA-06 | BP 文档重排的代价对数项 | `src/storage/knn_index/sparse/bp_reordering.cppm:146` | `float left_log_n = std::log2(mid - start);` | 算法-稀疏 |
| I-SPA-07 | LinScan 累加器 | `src/storage/knn_index/sparse/linscan_alg.cppm:115` | `scores[posting.doc_id_] += val * posting.val_;` | 算法-稀疏 |
| I-SPA-08 | SMVE 第一步随机投影 | `src/storage/knn_index/smve/smve_transform_impl.cpp:49` | `// Step 1: Projection - compute scores = tensor` | 算法-稀疏 |
| I-SPA-09 | 稀疏检索调用 BMP | `src/executor/operator/physical_scan/physical_match_sparse_scan_impl.cpp:565` | `bmp_handler->template SearchIndex<ResultType, DistFunc>(query, topn` | 算法-稀疏 |
| I-FTS-01 | 环形缓冲按序号保序 | `src/storage/invertedindex/ring.cppm:43` | `ring_buf_[off & cap_mask_] = elem;` | 并发 |
| I-FTS-02 | 环满时用条件变量阻塞 | `src/storage/invertedindex/ring.cppm:42` | `cv_full_.wait(lock, [this, off] { return off < off_ground_` | 并发 |
| I-FTS-03 | 内存词典是 RCU 映射 | `src/storage/invertedindex/memory_indexer.cppm:56` | `using PostingTableStore = RcuMap<std::string, PostingPtr>;` | 并发 |
| I-FTS-04 | 调用分词器 | `src/storage/invertedindex/column_inverter_impl.cpp:84` | `analyzer_->Analyze(val, *terms_once_);` | 算法-全文 |
| I-FTS-05 | 词项、文档号、位置三元组 | `src/storage/invertedindex/column_inverter_impl.cpp:113` | `positions_.emplace_back(term_ref, doc_id, it->word_offset_` | 算法-全文 |
| I-FTS-06 | 词项引用按前四字节做基数排序 | `src/storage/invertedindex/column_inverter_impl.cpp:168` | `ShiftBasedRadixSorter<u64, TermRefRadix, CompareTermRef, 24, true>` | 算法-全文 |
| I-FTS-07 | 文档号增量编码 | `src/storage/invertedindex/format/doc_list_encoder_impl.cpp:58` | `doc_list_buffer_.PushBack(0, doc_id - last_doc_id_);` | 算法-全文 |
| I-FTS-08 | 位置增量编码 | `src/storage/invertedindex/format/position_list_encoder_impl.cpp:38` | `pos_list_buffer_.PushBack(0, pos - last_pos_in_cur_doc_);` | 算法-全文 |
| I-FTS-09 | 每 128 条一个压缩块 | `src/storage/invertedindex/index_defines.cppm:43` | `constexpr u32 MAX_DOC_PER_RECORD = 128;` | 算法-全文 |
| I-FTS-10 | u32 字段用 SIMD 位打包 | `src/storage/invertedindex/format/posting_field.cppm:44` | `typedef IntEncoder<u32, SIMDBitPacking> Int32Encoder;` | 算法-全文 |
| I-FTS-11 | u16 字段用 NewPForDelta | `src/storage/invertedindex/format/posting_field.cppm:45` | `typedef IntEncoder<u16, NewPForDeltaCompressor> Int16Encoder;` | 算法-全文 |
| I-FTS-12 | VByte 变长编码 | `src/storage/invertedindex/format/vbyte_compress_encoder.cppm:24` | `len += slice_writer.WriteVInt(src[i]);` | 算法-全文 |
| I-FTS-13 | 跳表项携带 block-max 信息 | `src/storage/invertedindex/format/doc_list_encoder_impl.cpp:168` | `doc_skiplist_writer->AddItem(last_doc_id_, total_tf_, block_max_tf_` | 算法-全文 |
| I-FTS-14 | 跳表键也存增量 | `src/storage/invertedindex/format/skiplist_writer_impl.cpp:29` | `PushBack(0, last_doc_id - last_key_);` | 算法-全文 |
| I-FTS-15 | 跳表查找 | `src/storage/invertedindex/format/skiplist_reader_impl.cpp:15` | `bool SkipListReader::SkipTo(u32 query_doc_id, u32 &doc_id` | 算法-全文 |
| I-FTS-16 | FST 插入先找公共前缀 | `src/storage/invertedindex/fst/build_impl.cpp:52` | `unfinished_.FindCommonPrefixAndSetOutput(bs_ptr, bs_len, out);` | 算法-全文 |
| I-FTS-17 | FST 后缀共享靠定容哈希注册表 | `src/storage/invertedindex/fst/registry.cppm:53` | `size_t slot = key.Hash() & mask_;` | 算法-全文 |
| I-FTS-18 | FST 查询逐字节走转移 | `src/storage/invertedindex/fst/fst.cppm:161` | `bool found = node.FindInput(key_ptr[i], ti);` | 算法-全文 |
| I-FTS-19 | 落盘时词项写入 FST，值为元数据偏移 | `src/storage/invertedindex/memory_indexer_impl.cpp:657` | `fst_builder.Insert((u8 *)term.c_str(), term.length(), term_meta_offset);` | 算法-全文 |
| I-FTS-20 | 离线构建走外部归并 | `src/storage/invertedindex/memory_indexer_impl.cpp:925` | `std::make_unique<SortMergerTermTuple<TermTuple, u32>>(` | 算法-全文 |
| I-FTS-21 | 败者树容量取 2 的幂 | `src/storage/invertedindex/common/loser_tree.cppm:52` | `k_(round_up_to_power_of_two(k)), losers_(2 * k_)` | 算法-全文 |
| I-FTS-22 | 段合并按词项优先队列归并 | `src/storage/invertedindex/segment_term_posting.cppm:59` | `using PriorityQueue = std::priority_queue<SegmentTermPosting *` | 算法-全文 |
| I-FTS-23 | 合并时重定位文档号 | `src/storage/invertedindex/posting_merger_impl.cpp:183` | `u32 base_doc_id = base_row_id - merge_base_rowid;` | 算法-全文 |
| I-FTS-24 | 列长度文件按 u32 数组读取 | `src/storage/invertedindex/search/column_length_io_impl.cpp:63` | `column_lengths_ = (const u32 *)current_chunk_buffer_handle_.GetData();` | 算法-全文 |
| I-FTS-25 | BM25 参数 k1 | `src/storage/invertedindex/search/bm25_ranker_impl.cpp:25` | `constexpr float k1 = 1.2F;` | 算法-全文 |
| I-FTS-26 | BM25 词频饱和项 | `src/storage/invertedindex/search/bm25_ranker_impl.cpp:32` | `(k1 + 1.0F) * tf / (tf + k1 * (1.0F - b + b * column_len / avg_column_len))` | 算法-全文 |
| I-FTS-27 | 平滑 IDF | `src/storage/invertedindex/search/term_doc_iterator_impl.cpp:70` | `std::log1p((total_df_ - doc_freq_ + 0.5F) / (doc_freq_ + 0.5F))` | 算法-全文 |
| I-FTS-28 | 词项分数上界（供剪枝） | `src/storage/invertedindex/search/term_doc_iterator_impl.cpp:72` | `bm25_score_upper_bound_ = bm25_common_score_ *` | 算法-全文 |
| I-FTS-29 | 查询节点虚函数生成迭代器 | `src/storage/invertedindex/search/query_node.cppm:102` | `virtual std::unique_ptr<DocIterator> CreateSearch(CreateSearchParams params` | 算法-全文 |
| I-FTS-30 | 迭代器核心接口：跳到不小于给定文档号 | `src/storage/invertedindex/search/doc_iterator.cppm:93` | `virtual bool Next(RowID doc_id) = 0;` | 算法-全文 |
| I-FTS-31 | AND 的对齐循环 | `src/storage/invertedindex/search/and_iterator_impl.cpp:76` | `if (target_doc_id == children_[0]->DocID()) {` | 算法-全文 |
| I-FTS-32 | OR 用 1 起始下标的手写堆 | `src/storage/invertedindex/search/or_iterator.cppm:43` | `std::vector<DocIteratorEntry> iterator_heap_; // children begin with 1` | 算法-全文 |
| I-FTS-33 | AND NOT 迭代器 | `src/storage/invertedindex/search/query_node_impl.cpp:533` | `return std::make_unique<AndNotIterator>(std::move(sub_doc_iters));` | 算法-全文 |
| I-FTS-34 | 短语查询带 slop 的位置窗口判定 | `src/storage/invertedindex/search/phrase_doc_iterator_impl.cpp:299` | `step.max_phrase_pos - step.min_phrase_pos > int(this->slop_)` | 算法-全文 |
| I-FTS-35 | WAND 选 pivot（上界前缀和超过阈值） | `src/storage/invertedindex/search/blockmax_wand_iterator_impl.cpp:331` | `if (sum_score_ub > threshold_) {` | 算法-全文 |
| I-FTS-36 | Block-Max 二次检查 | `src/storage/invertedindex/search/blockmax_wand_iterator_impl.cpp:356` | `sum_score_bm += sorted_iterators_[i]->BlockMaxBM25Score();` | 算法-全文 |
| I-FTS-37 | 提前终止算法的自动选择 | `src/storage/invertedindex/search/query_node_impl.cpp:632` | `choose_algo = EarlyTermAlgo::kHeapBMW;` | 算法-全文 |
| I-FTS-38 | 结果堆阈值回灌迭代器 | `src/executor/operator/physical_match_impl.cpp:160` | `iter->UpdateScoreThreshold(result_heap.GetScoreThreshold());` | 算法-全文 |
| I-FTS-39 | 全文过滤包成查询树根节点 | `src/executor/operator/physical_match_impl.cpp:251` | `std::make_unique<FilterQueryNode>(common_query_filter_.get()` | 算法-全文 |
| I-FTS-40 | 分词器虚接口加回调钩子 | `src/common/analyzer/analyzer.cppm:59` | `virtual int AnalyzeImpl(const Term &input, void *data, HookType func)` | 算法-全文 |
| I-FTS-41 | 中文分词持有 cppjieba | `src/common/analyzer/chinese_analyzer.cppm:59` | `cppjieba::Jieba *jieba_{nullptr};` | 算法-全文 |
| I-SEC-01 | PGM 学习索引的参数 | `src/storage/secondary_index/secondary_index_pgm.cppm:38` | `using type = PGMIndex<T, 64, 4, float>;` | 算法-二级索引 |
| I-SEC-02 | PGM 查询返回位置与上下界 | `src/storage/secondary_index/secondary_index_pgm.cppm:219` | `auto [pos, lo, hi] = pgm_index_->search(val);` | 算法-二级索引 |
| I-SEC-03 | 字符串键转 u64 哈希 | `src/storage/secondary_index/secondary_index_data.cppm:47` | `concept ConvertToHashU64 = IsAnyOf<T, VarcharT, std::string_view>;` | 算法-二级索引 |
| I-SEC-04 | 低基数：唯一键配位图 | `src/storage/secondary_index/secondary_index_data_impl.cpp:84` | `std::vector<Bitmap> offset_bitmaps_;` | 算法-二级索引 |
| I-SEC-05 | chunk 合并用优先队列多路归并 | `src/storage/secondary_index/secondary_index_data_impl.cpp:135` | `std::priority_queue<std::tuple<OrderedKeyType, u32, u32>,` | 算法-二级索引 |
| I-SEC-06 | binary fuse 过滤器构建 | `src/storage/fast_rough_filter/binary_fuse_filter.cppm:74` | `bool populate_ret = binary_fuse8_populate(data, size, &filter);` | 算法-二级索引 |
| I-SEC-07 | min-max 过滤判定 | `src/storage/fast_rough_filter/min_max_data_filter.cppm:106` | `return original_value >= min_;` | 算法-二级索引 |
| I-SEC-08 | 过滤器就绪标志 | `src/storage/fast_rough_filter/fast_rough_filter.cppm:73` | `finished_build_minmax_filter_.test(std::memory_order_acquire)` | 并发 |
| I-SEC-09 | JSON 展平成词项 | `src/storage/json_index/json_flattener_impl.cpp:56` | `term.term_ = path + ":s:" + val.get<std::string>();` | 算法-二级索引 |
| I-FUS-01 | PLAID 精排候选数 | `src/storage/knn_index/plaid/plaid_index_impl.cpp:880` | `const u32 n_to_rerank = std::min(n_full_scores` | 算法-融合排序 |
| I-FUS-02 | RRF 公式 | `src/executor/operator/physical_fusion_impl.cpp:235` | `doc.fusion_score_ += 1.0F / (rank_constant + rank);` | 算法-融合排序 |
| I-FUS-03 | RRF 常数默认 60 | `src/executor/operator/physical_fusion_impl.cpp:120` | `size_t rank_constant = 60;` | 算法-融合排序 |
| I-FUS-04 | 加权求和 | `src/executor/operator/physical_fusion_impl.cpp:340` | `doc.fusion_score_ += weights[i] * score;` | 算法-融合排序 |
| I-FUS-05 | atan 分数归一化 | `src/executor/operator/physical_fusion_impl.cpp:312` | `score = std::atan(score) / std::numbers::pi + 0.5;` | 算法-融合排序 |
| I-FUS-06 | match_tensor 重排 | `src/executor/operator/physical_fusion_impl.cpp:457` | `CalculateFusionMatchTensorRerankerScores(rerank_docs, buffer_mgr` | 算法-融合排序 |
| I-SIMD-08 | 预取的底层实现 | `src/common/simd/simd_functions.cpp:27` | `__builtin_prefetch(ptr, 0 /* rw:r */, 3 /* locality: high*/);` | 内存与对齐 |
| I-SIMD-09 | 距离策略类构造时绑定 SIMD 函数指针 | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:66` | `SIMDFunc = GetSIMD_FUNCTIONS().HNSW_F32L2_16_ptr_;` | SIMD |
| I-SIMD-10 | 分配步骤走 SIMD top-1 函数指针 | `src/storage/knn_index/knn_ivf/kmeans_partition.cppm:206` | `GetSIMD_FUNCTIONS().SearchTop1WithDisF32U32_func_ptr_;` | SIMD |
| I-SIMD-11 | 运行时 CPU 特性检测 | `src/common/simd/NGT_CpuInfo_SimdType.h:68` | `return __builtin_cpu_supports("avx2") > 0;` | SIMD |
| I-SIMD-12 | 按特性返回函数指针 | `src/common/simd/simd_init_impl.cpp:81` | `return &F32L2AVX512;` | SIMD |
| I-SIMD-13 | 距离函数指针类型 | `src/common/simd/simd_init.cppm:32` | `F32DistanceFuncType = f32 (*)(const f32 *, const f32 *, size_t);` | SIMD |
| I-SIMD-14 | 函数指针表的懒初始化单例 | `src/common/simd/simd_functions.cppm:80` | `static SIMD_FUNCTIONS simd_functions;` | SIMD |
| I-SIMD-15 | 非对齐加载 | `src/common/simd/hnsw_simd_func.cppm:69` | `v1 = _mm512_loadu_ps(pv1);` | SIMD |
| I-SIMD-16 | FMA 乘加 | `src/common/simd/hnsw_simd_func.cppm:74` | `mul = _mm512_fmadd_ps(v1, v2, mul);` | SIMD |
| I-SIMD-17 | AVX512 水平求和 | `src/common/simd/hnsw_simd_func.cppm:79` | `float mul_res = _mm512_reduce_add_ps(mul);` | SIMD |
| I-SIMD-18 | AVX2 整数水平求和工具 | `src/common/simd/simd_common_tools.cppm:104` | `export int hsum_8x32_avx2(__m256i v) {` | SIMD |
| I-SIMD-19 | 对齐的栈上临时数组 | `src/common/simd/hnsw_simd_func.cppm:966` | `alignas(64) float TmpRes[16];` | 内存与对齐 |
| I-SIMD-20 | 尾部用标量函数补算 | `src/common/simd/hnsw_simd_func.cppm:992` | `F32L2BF(pv1 + (dim & ~15), pv2 + (dim & ~15), dim & 15)` | SIMD |
| I-SIMD-21 | i8 内积的 maddubs 技巧 | `src/common/simd/hnsw_simd_func.cppm:289` | `msb = _mm256_maddubs_epi16(_mm256_and_si256(v1, highest_bit), v2);` | SIMD |
| I-SIMD-22 | AVX512 掩码加载（位向量内积） | `src/common/simd/maxsim_simd_funcs.cppm:72` | `__m512 sum = _mm512_maskz_loadu_ps(v2_16[0], v1);` | SIMD |
| I-SIMD-23 | 比较后取掩码做下标压缩 | `src/common/simd/emvb_simd_funcs.cppm:54` | `_mm256_movemask_ps(_mm256_cmp_ps(current_values, broad_threshold` | SIMD |
| I-SIMD-24 | 汉明距离用向量化 popcount | `src/common/simd/distance_simd_functions_impl.cpp:98` | `result += popcount_avx2(xor_result);` | SIMD |
| I-SIMD-25 | 批量 BM25 的 AVX2 实现 | `src/common/simd/batch_bm25_simd_funcs.cppm:60` | `_mm256_div_ps(_mm256_mul_ps(bm25_common_score, tf_f)` | SIMD |
| I-SIMD-26 | 非 x86 平台走 simde | `src/common/simd/simd_common_intrin_include.h:20` | `#include <simde/x86/avx512.h>` | SIMD |

### 6.6 索引与检索代码里不常见或高难度的 C++ 写法（I-ADV）

下面每条给出写法、证据位置和该行的原文。

- **I-ADV-01** **模板模板参数**：把比较器模板本身当参数传入。证据：`src/storage/knn_index/knn_ivf/ivf_index_search.cppm:98` 的 `template <typename, typename> typename C,`。
- **I-ADV-02** **concept 约束迭代器形状**：要求嵌套类型，并约束成员函数的返回类型。证据：`src/storage/knn_index/knn_hnsw/hnsw_common.cppm:37` 的 `concept DataIteratorConcept = requires(Iterator iter) {`。
- **I-ADV-03** **不起约束作用的 requires 写法**：同文件 124 行的 `FilterConcept`，`requires` 体内只是一个表达式语句。它只检查该表达式能否通过编译，不检查其值，所以实际上没有约束效果。这一条是依据语言规则的推断，没有编译验证。
- **I-ADV-04** **用 concept 检测嵌套类型**：`src/storage/knn_index/knn_hnsw/dist_func_lsg_wrapper.cppm:122` 的 `concept IsLSGDistance = requires { typename Distance::LSG; };`。
- **I-ADV-05** **`std::void_t` 检测惯用法**（C++17 风格的 SFINAE）：`src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:59` 的 `struct has_compress_type<T, std::void_t<typename T::CompressType>> : std::true_type {};`。
- **I-ADV-06** **requires 子句做类模板偏特化分派**：`src/storage/secondary_index/secondary_index_pgm.cppm:36` 的 `requires std::is_integral_v<T> || std::is_same_v<T, float>`。
- **I-ADV-07** **`if constexpr` 分支内的 `static_assert(false, …)`**：依赖较新标准对被丢弃分支的放宽。证据：`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:152`。
- **I-ADV-08** **按非类型模板参数选择返回类型**：`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:116` 的 `std::conditional_t<ColumnLogicalType == LogicalType::kEmbedding, VertexType, LabelType>`。
- **I-ADV-09** **`std::variant` 加 `std::visit` 加泛型 lambda 做类型擦除**：`src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:39` 和 `:125`。
- **I-ADV-10** **重载集合访问者**：`src/storage/fast_rough_filter/min_max_data_filter.cppm:172` 的 `return std::visit(Overload{`。
- **I-ADV-11** **包展开生成 variant**：同文件 145 行的 `std::variant<std::monostate, InnerMinMaxDataFilterT<Args>...>`。
- **I-ADV-12** **依赖名上的 `template` 消歧与 `decltype` 推导**：`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:501` 的 `decltype(VecStoreType::template ToLVQ<i8>())`。
- **I-ADV-13** **显式调用泛型 lambda 的模板调用运算符**：`src/storage/knn_index/knn_ivf/ivf_index_storage.cppm:151` 的 `func.template operator()<EmbeddingDataType::kElemUInt8>()`。
- **I-ADV-14** **右值限定成员函数**：只允许对将亡对象调用。证据：`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:547`，该行末尾是 `CompressToLVQ() && {`。
- **I-ADV-15** **按布尔模板参数偏特化出只读视图**：
  - `src/storage/knn_index/knn_hnsw/data_store/data_store_util.cppm:39` 的 `class ArrayPtr<T, false> {`
  - `src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:454` 的 `class GraphStoreInner<false> : public GraphStoreInnerBase<false> {`
- **I-ADV-16** **柔性数组成员加 `reinterpret_cast` 的手工内存布局**：`src/storage/knn_index/knn_hnsw/data_store/graph_store.cppm:35` 和 `:245`。柔性数组是编译器扩展，不是标准 C++。
- **I-ADV-17** **placement new 套在 `new char[]` 上，析构时转回 `char*` 再 `delete[]`**：`src/storage/knn_index/knn_hnsw/data_store/rabitq_vec_store.cppm:102` 的 `inner_(new(new char[compress_data_size]) QueryData)`；`lvq_vec_store.cppm:53` 同理。
- **I-ADV-18** **lambda 类型作删除器**（C++20 的无状态 lambda 可默认构造）：`src/storage/knn_index/emvb/emvb_search_impl.cpp:39` 的 `std::unique_ptr<f32[], decltype([](f32 *p) { std::free(p); })>`。
- **I-ADV-19** **`index_sequence` 偏特化加折叠表达式**：同文件 159 行的 `struct GetMaxSimSumUp<FIXED_QUERY_TOKEN_NUM, std::index_sequence<I...>> {` 和 161 行的 `(GetMaxSim32Width<FIXED_QUERY_TOKEN_NUM, I * 32>(centroid_distances, doclen) + ...);`。
- **I-ADV-20** **显式实例化与 `extern template`**：`src/storage/knn_index/emvb/emvb_search_impl.cpp:427` 的 `template class EMVBSearch<32>;`，以及 `emvb_search.cppm:24` 的 `extern template class EMVBSharedVec<u32>;`。
- **I-ADV-21** **标准库 concept 直接约束模板参数**：`src/storage/knn_index/emvb/product_quantizer.cppm:35` 的 `template <std::unsigned_integral SUBSPACE_CENTROID_TAG, u32 SUBSPACE_NUM>`。
- **I-ADV-22** **位运算技巧**：
  - 用 `__builtin_ctzll` 求 2 的幂的指数：`src/storage/knn_index/knn_hnsw/data_store/data_store.cppm:108`
  - 向上对齐：`src/storage/knn_index/knn_hnsw/data_store/rabitq_vec_store.cppm:33` 的 `(num + align_size - 1) & ~(align_size - 1)`
  - 高 4 位与低 4 位打包：`src/storage/invertedindex/fst/node.cppm:135`
- **I-ADV-23** **`std::bit_cast` 做浮点与整数互转序列化**：`src/storage/invertedindex/format/doc_list_encoder_impl.cpp:93`。
- **I-ADV-24** **constexpr 递归哈希用作 `switch` 标签**：`src/common/analyzer/analyzer_pool_impl.cpp:46` 的 `constexpr u64 Str2Int(const char *str, u64 last_value = basis) {`。
- **I-ADV-25** **查表**：
  - 256 项常量表：`src/storage/invertedindex/fst/common_inputs.cppm:21` 的 `const u8 COMMON_INPUTS[256] = {`
  - 对齐的掩码表：`src/common/simd/simd_common_tools_impl.cpp:27` 的 `alignas(64) u32 masks[256][8] = {};`
- **I-ADV-26** **原子操作**：
  - 无锁跳表的 CAS：`src/storage/invertedindex/common/skiplist.cppm:62` 的 `atomic_compare_exchange_strong(&next_[h], &old, val)`
  - `atomic_flag` 的带内存序读取：`src/storage/knn_index/knn_ivf/ivf_index_data_in_mem_impl.cpp:105`
  - 原子浮点数组：`src/storage/knn_index/sparse/bp_reordering.cppm:38`
- **I-ADV-27** **同时锁两把互斥量以避免死锁**：`src/storage/knn_index/emvb/emvb_shared_vec.cppm:44` 的 `std::scoped_lock lock(rw_mutex_, other.rw_mutex_);`。
- **I-ADV-28** **手写二叉堆**：1 起始下标，距离数组与 ID 数组并行存放。证据：`src/storage/knn_index/result_handler.cppm:64`，`src/storage/invertedindex/search/score_result_heap.cppm:38`。
- **I-ADV-29** **宏生成非 const 版本成员函数**（双重 `const_cast`）：`src/storage/knn_index/knn_ivf/ivf_index_storage_parts_impl.cpp:325`。
- **I-ADV-30** **编译器指令与分支提示**：
  - `src/common/simd/distance_simd_functions_impl.cpp:23` 的 `_Pragma("clang loop vectorize(enable) interleave(enable)")`
  - `src/storage/invertedindex/search/blockmax_wand_iterator_impl.cpp:301` 的 `[[unlikely]]`
  - `src/common/analyzer/ngram_analyzer_impl.cpp:29` 起的函数签名使用了 `__restrict`
- **I-ADV-31** **`std::make_unique_for_overwrite` 跳过值初始化**：`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:126`。
- **I-ADV-32** **`std::exchange` 写移动构造**：同文件 74 行。



## 7. 测试体系（I-TST）

结论先行：工程有四层测试，分别是进程内的 GoogleTest 单元测试、通过 PostgreSQL 线协议驱动的 sqllogictest、通过 Python SDK 驱动的 pytest，以及独立的 C++ 基准程序。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
|---|---|---|---|---|
| I-TST-01 | GoogleTest 入口 | `src/unit_test/main.cpp:17-20` | `::testing::InitGoogleTest(&argc, argv); return RUN_ALL_TESTS();`。全部测试编译成一个可执行文件 `test_main`。 | 单元测试 |
| I-TST-02 | 测试规模与三种测试宏 | 统计命令：`/usr/bin/grep -rE '^TEST_F\(' src/unit_test \| wc -l`，其余同理 | 282 个 `*_ut.cpp` 文件；`TEST_F` 725 处，`TEST_P` 322 处，`TEST` 14 处，`INSTANTIATE_TEST_SUITE_P` 79 处。 | 单元测试 |
| I-TST-03 | 测试基类模板 | `src/unit_test/base_test.cppm:29-30`、`57-81`、`104-110` | `BaseTestWithParam<T>` 提供配置文件路径常量（`test/data/config/*.toml`）、固定的数据目录 `/var/infinity/*` 和清理目录的辅助函数。因此单元测试要求 `/var/infinity` 可读写。 | 单元测试 |
| I-TST-04 | 参数化测试用不同配置文件跑同一组用例 | `src/unit_test/planner/explain_basic_ut.cpp:72` | `INSTANTIATE_TEST_SUITE_P(TestWithDifferentParams, ExplainBasicTest, ::testing::Values(BaseTestParamStr::NEW_CONFIG_PATH));`。常见的参数组合是开关虚拟文件系统、开关后台任务。 | 单元测试 |
| I-TST-05 | 测试文件是模块实现分区，宏靠全局模块片段引入 | `src/unit_test/storage/wal/wal_entry_ut.cpp:15-21` | `module; #include "unit_test/gtest_expand.h" module infinity_core:ut.wal_entry; import :ut.base_test;`。 | 单元测试与模块 |
| I-TST-06 | 断言异常时临时关闭调用栈打印 | `src/unit_test/gtest_expand.h:35-40` | 宏 `EXPECT_THROW_WITHOUT_STACKTRACE(statement, expected_exception)`。 | 单元测试 |
| I-TST-07 | 在测试里直接跑 SQL 的辅助类 | `src/unit_test/test_helper/sql_runner.cppm:23-26` | `static std::shared_ptr<DataTable> Run(const std::string &sql_text, bool print = true);`。 | 单元测试 |
| I-TST-08 | 慢用例用名字前缀过滤 | `.github/workflows/tests.yml:280` | `./test_main --gtest_filter=-*SLOW_*`。 | 单元测试 |
| I-TST-09 | sqllogictest 的文件格式 | `test/sql/dql/result_cache/cached_knn_scan.slt:1-30` | `statement ok` 后跟一条应当成功的语句；`query I` 后跟查询，`----` 之后是期望输出。`test/sql/` 下有 174 个 `.slt` 文件，分 `ddl`、`dml`、`dql`、`explain`、`show`、`snapshot`、`config` 等目录。 | 集成测试 |
| I-TST-10 | sqllogictest 的执行方式 | `tools/sqllogictest.py:86`，`scripts/Dockerfile_infinity_builder_ubuntu22:31` | 脚本对每个文件调用外部程序 `sqllogictest`（sqllogictest-rs），它通过 PostgreSQL 线协议连接正在运行的 `infinity` 进程。这也是 SQL 文本解析路径的主要覆盖手段。 | 集成测试 |
| I-TST-11 | Python 测试的组织 | `python/test_pysdk/conftest.py:39-71`，`pytest.ini:1-6` | 用 pytest 夹具建立连接，可选 Thrift 或 HTTP（`--http` 选项）；标记有 `slow`、`ubsan`、`complex`。另有 `parallel_test`（并发）、`restart_test`（重启恢复与跨引擎校验）、`test_cluster`（集群）三组。 | 集成测试 |
| I-TST-12 | C++ 基准程序 | `benchmark/local_infinity/CMakeLists.txt:2`、`59`、`115`、`173`、`228`、`278`、`332` | 7 个目标：`infinity_benchmark`、`knn_import_benchmark`、`knn_query_benchmark`、`fulltext_benchmark`、`sparse_benchmark`、`bmp_benchmark`、`hnsw_benchmark`；另有通过 Thrift 访问的 `remote_query_benchmark`。命令行用 CLI11 解析（`benchmark/local_infinity/knn/hnsw_benchmark.cpp:112`）。 | 基准测试 |
| I-TST-13 | 覆盖率与对象存储依赖 | `.github/workflows/tests.yml:231`、`290-291` | 单元测试运行前要启动一个 MinIO 容器，用来测试 S3 存储后端；覆盖率报告排除了 `unit_test`、`third_party` 和 `.cppm` 文件。 | 持续集成 |

## 8. 两条完整调用链

下面每一跳都给出文件、函数和行号，并写明初学者在这一跳需要懂的语法和概念。

### 8.1 调用链一：一条向量近邻查询，从网络入口到 HNSW 图搜索再返回

示例语句是 `SELECT c1, Distance() FROM t SEARCH MATCH VECTOR (c2, [0.3, 0.3, 0.2, 0.2], 'float', 'l2', 3);`（取自 `test/sql/dql/result_cache/cached_knn_scan.slt:28`）。这条查询有两个入口。通过 PostgreSQL 线协议或 `Infinity::Query` 发来的 SQL 文本要经过第 2 跳的词法和语法分析。通过 Thrift 发来的 Python SDK 请求不经过 SQL 解析器，服务端在 `InfinityThriftService::Select`（`src/network/infinity_thrift_service_impl.cpp:469`）里把请求字段逐个转换成语法树节点，再调用 `Infinity::Search`（`src/main/infinity_impl.cpp:1147`，第 1240 行调用 `QueryStatement`），从第 3 跳开始与 SQL 路径汇合。

| 跳 | 文件与行号 | 函数 | 这一跳做什么 | 需要懂的语法和概念 |
|---|---|---|---|---|
| 1 | `src/network/pg_server_impl.cpp:85`、`88-91`；`src/network/connection_impl.cpp:63`、`106`、`153-170` | `PGServer::Run`、`PGServer::StartConnection`、`Connection::Run`、`Connection::HandleRequest`、`Connection::HandlerSimpleQuery` | 服务端用 Boost.Asio 接受连接，每个连接起一个线程，循环读取 PG 消息；简单查询消息的文本交给 `query_context->Query(query)`（第 158 行），结果由 `SendTableDescription` 和 `SendQueryResponse` 写回。 | TCP 套接字与请求应答协议；`boost::bind` 绑定成员函数；lambda 捕获；`std::thread`；PG 线协议的消息帧格式。 |
| 2 | `src/main/query_context_impl.cpp:89-94`；`src/parser/sql_parser.cpp:36-42`；`src/parser/parser.y:1645`、`3171-3172` | `QueryContext::Query`、`SQLParser::Parse`、bison 生成的 `sqlparse` | `sql_scan_string` 把文本交给 flex 生成的可重入扫描器，`sqlparse(scanner_, result)` 运行语法分析。`MATCH VECTOR (...)` 规则的语义动作里 `new infinity::KnnExpr()` 创建语法树节点。 | 词法分析与上下文无关文法；LALR 语法分析；bison 的 `$$`、`$1` 记法；裸指针的所有权；C 风格接口。 |
| 3 | `src/main/query_context_impl.cpp:116-123`、`125`、`186-187` | `QueryContext::QueryStatement`、`QueryStatementInternal`、`BeginTxn` | 外层循环在事务冲突时重试；内层先为这条语句开启一个事务（第 596 行的 `BeginTxnShared`），拿到开始时间戳作为读快照。 | `do ... while` 循环；`try` 块；事务与快照读的概念；`std::unique_ptr` 成员。 |
| 4 | `src/main/query_context_impl.cpp:218`；`src/planner/logical_planner_impl.cpp:135`、`270-273`；`src/planner/query_binder_impl.cpp:83`；`src/planner/expression_binder_impl.cpp:898`、`981`；`src/planner/bound_select_statement_impl.cpp:313-318` | `LogicalPlanner::Build`、`BuildSelect`、`QueryBinder::BindSelect`、`ExpressionBinder::BuildKnnExpr`、`BoundSelectStatement::BuildPlan` | 绑定器把表名和列名解析成目录里的对象，把 `KnnExpr` 语法节点变成带类型的 `KnnExpression`，再生成 `LogicalKnnScan` 逻辑计划节点。 | 名字解析与类型检查；语法树与逻辑计划的区别；`std::make_shared`；`std::dynamic_pointer_cast`；继承层次上的向下转型。 |
| 5 | `src/main/query_context_impl.cpp:230-232`；`src/planner/optimizer_impl.cpp:40-46`、`56` | `Optimizer::optimize` | 依次应用规则：`ApplyFastRoughFilter`、`IndexScanBuilder`、`ColumnPruner`、`LazyLoad`、`ColumnRemapper`，开启结果缓存时再加 `ResultCacheGetter`。 | 基于规则的优化；访问者式的树遍历；`std::vector<std::unique_ptr<OptimizerRule>>` 与虚函数分派。 |
| 6 | `src/main/query_context_impl.cpp:238`；`src/executor/physical_planner_impl.cpp:323-324`、`1090-1106` | `PhysicalPlanner::BuildPhysicalOperator`、`BuildKnn` | `LogicalKnnScan` 变成 `PhysicalKnnScan`；当扫描需要并行时，上面再加一个 `PhysicalMergeKnn` 把各任务的局部前 K 个结果合并。 | 逻辑算子与物理算子的区别；`switch` 配合 `enum class`；`std::unique_ptr` 的转移。 |
| 7 | `src/main/query_context_impl.cpp:250`；`src/executor/fragment_builder_impl.cpp:100`、`229`、`289` | `FragmentBuilder::BuildFragment`、`BuildFragments` | 把物理算子树切成计划片段（一个片段是一段可以独立并行执行的算子序列）。`kKnnScan` 所在的片段以表为数据源，按任务数标记为串行物化或并行物化（第 289-299 行）。`kMergeKnn` 留在当前片段里并以本地队列为数据源，它的子节点被切进一个新建的子片段，子片段的汇节点也是本地队列（第 229-243 行）。 | 流水线执行模型；树的递归遍历；父子片段之间靠队列传数据。 |
| 8 | `src/main/query_context_impl.cpp:255-256`；`src/scheduler/fragment_context_impl.cpp:459-480`、`721`、`957`、`1210` | `FragmentContext::BuildTask`、`MakeSourceState`、`MakeSinkState`、`CreateTasks` | 为每个片段创建上下文（串行物化、并行物化、并行流式三种），按并行度生成若干 `FragmentTask`，并给每个任务准备源状态、算子状态和汇状态。 | 工厂式的对象创建；`std::unique_ptr<基类>` 指向派生类；每个任务一份状态、多任务共享一份只读数据的设计。 |
| 9 | `src/main/query_context_impl.cpp:260`；`src/scheduler/task_scheduler_impl.cpp:60-86`、`121-178`、`218-220`、`223-262` | `TaskScheduler::Schedule`、`ScheduleTask`、`WorkerLoop` | 调度器在初始化时为每个 CPU 核创建一个工作线程并绑核，每个线程有一个阻塞队列。`Schedule` 把起始片段的任务投给负载最轻的线程。工作线程循环取任务并调用 `OnExecute`。 | 线程池与每线程队列；条件变量；线程亲和性；`std::list` 迭代器；轮转执行多个任务。 |
| 10 | `src/scheduler/fragment_task_impl.cpp:47`、`69`、`84`、`118` | `FragmentTask::OnExecute` | 先执行源算子，再从后向前依次调用各算子的 `Execute(query_context, operator_state)`，最后执行汇算子。执行中抛出的异常在这里被捕获并转成 `Status`。 | 虚函数 `Execute`；逆序循环；异常转错误码；算子之间靠 `OperatorState` 里的数据块传数据。 |
| 11 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:267`、`286`、`323`、`510-698` | `PhysicalKnnScan::Execute`、`ExecuteInternalByColumnLogicalType`、`ExecuteInternalByColumnDataType`、`ExecuteInternalByColumnDataTypeAndQueryDataType` | 先按列的逻辑类型、元素类型、距离类型逐层分派到一个模板实例。然后用共享的原子计数器领取工作：`current_block_idx_++` 领一个没有索引的数据块做暴力扫描（第 549 行），`current_index_idx_++` 领一个段的索引做索引搜索（第 595 行）。搜索前用删除位图和过滤条件算出 `bitmask`（第 609-620 行）。 | 函数模板的逐层实例化；原子自增做无锁任务分发；位图；`dynamic_cast` 取具体的合并堆类型。 |
| 12 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:845-979` | `ExecuteHnswSearch` | 对这个段的每个索引分块，从缓冲管理器取出索引并映射到内存（第 961-969 行），不加锁搜索；对还在内存里的索引加锁搜索（第 972-976 行）。内积和余弦的距离要取反（第 939-945 行），结果行号由段号和段内偏移拼成 `RowID`，送进 `merge_heap->Search`。 | lambda 作为局部函数；`std::tie` 解包元组；`reinterpret_cast`；内存映射；`[[fallthrough]]`；最大堆保留前 K 个。 |
| 13 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:39`、`115-130` | `HnswHandler::SearchIndex` | `AbstractHnsw` 是一个装着所有 HNSW 模板实例的 `std::variant`，`std::visit` 加泛型 lambda 找到实际类型后调用它的 `KnnSearch`。 | `std::variant` 与 `std::visit`；`decltype` 与 `std::decay_t`；`index->template KnnSearch<...>` 的写法。 |
| 14 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:417-430`、`312-327`、`203-211`、`119-200` | `KnnHnsw::KnnSearch`、`KnnSearchInner`、`SearchLayerNearest`、`SearchLayer` | 从最高层的入口点开始，每层用贪心搜索找最近的一个点，下到第 0 层后用候选堆和结果堆做宽度为 `ef` 的搜索。访问过的顶点用 `std::vector<bool>` 标记，邻居向量提前预取，过滤器在加入结果时判断。 | HNSW 的分层图与贪心搜索；两个堆的配合；`if constexpr`；非类型模板参数 `WithLock`；`std::shared_lock`；CPU 预取。 |
| 15 | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm:48`、`63-68`；`src/common/simd/simd_functions.cppm:29`、`79`；`src/common/simd/simd_init_impl.cpp:80-90`；`src/common/simd/hnsw_simd_func.cppm:55`、`99`、`157` | `PlainL2Dist` 的构造函数与调用运算符、`GetSIMD_FUNCTIONS` | 距离对象在构造时按维度选好函数指针，搜索时每次距离计算都是一次间接调用，落到 AVX-512、AVX2、SSE2 或标量实现之一。 | 函数指针；策略类；SIMD 内建函数；欧氏距离平方的计算。 |
| 16 | `src/executor/operator/physical_scan/physical_knn_scan_impl.cpp:698-760`；`src/executor/operator/physical_scan/physical_merge_knn_impl.cpp:44`、`84-123` | `PhysicalKnnScan` 的收尾部分、`PhysicalMergeKnn::Execute`、`ExecuteInner` | 所有块和索引都处理完后，任务把自己的前 K 个结果排好序，按行号取出要输出的列。父片段的 `PhysicalMergeKnn` 把各任务的结果再合并成全局前 K 个。 | 归并多路前 K 个；按行号回表取列；数据块与列向量。 |
| 17 | `src/executor/operator/physical_sink_impl.cpp:67-90`、`255`；`src/executor/fragment/plan_fragment_impl.cpp:59`；`src/scheduler/fragment_context_impl.cpp:1286`；`src/main/query_context_impl.cpp:261-266` | `PhysicalSink::Execute`、`PlanFragment::GetResult`、`SerialMaterializedFragmentCtx::GetResultInternal`、`QueryContext::CommitTxn` | 根片段的汇算子把结果块放进结果状态，发起查询的线程在 `GetResult` 里通过 `Notifier::Wait`（`src/scheduler/fragment_context.cppm:70-72`，互斥锁加条件变量）等所有任务结束后取到 `DataTable`，然后提交这个只读事务。 | 生产者与消费者之间的等待通知；`std::shared_ptr<DataTable>`；只读事务提交不写日志。 |
| 18 | `src/network/connection_impl.cpp:176`、`393`；Thrift 路径是 `src/network/infinity_thrift_service_impl.cpp:775`、`2989`、`3011`、`3049`、`3347` | `Connection::SendTableDescription`、`SendQueryResponse`；`InfinityThriftService::ProcessDataBlocks`、`ProcessColumns`、`HandleEmbeddingType` | PG 路径把每行编码成文本消息写回套接字。Thrift 路径把每个列向量的内存整体拷进响应结构的二进制字段，由 SDK 在客户端解码。 | 序列化；列式结果与行式结果的差别；`std::span`；字节序。 |

### 8.2 调用链二：一次 INSERT，从入口到预写日志落盘与内存索引更新

示例是 Python SDK 调用 `table.insert([...])`。服务端的事务提交分成「上半部」和「下半部」：上半部在发起查询的线程里做冲突检测并把日志交给日志线程；下半部在日志落盘之后由专门的线程把数据真正写进存储结构和内存索引。

| 跳 | 文件与行号 | 函数 | 这一跳做什么 | 需要懂的语法和概念 |
|---|---|---|---|---|
| 1 | `src/network/thrift_server_impl.cpp:46-50`、`107-108`、`127` | `InfinityServiceCloneFactory::getHandler`、`PoolThriftServer` 的启动代码 | `TThreadPoolServer` 为每个连接从线程池取一个线程，处理器工厂为每个连接 `new` 一个 `InfinityThriftService`。 | Thrift 的服务端骨架（处理器、协议、传输三层）；工厂模式；`final` 类。 |
| 2 | `src/network/infinity_thrift_service_impl.cpp:327-371` | `InfinityThriftService::Insert` | 用会话号找到 `Infinity` 对象（第 328 行），把请求里的每个常量字段用 `GetParsedExprFromProto` 转成 `ParsedExpr`（第 360 行），组成 `InsertRowExpr` 列表后调用 `infinity->Insert`（第 370 行），最后 `ProcessQueryResult` 填充响应。 | 结构化绑定；Thrift 生成的请求结构体；裸指针容器的所有权转移。 |
| 3 | `src/main/infinity_impl.cpp:902-932` | `Infinity::Insert` | 取得 `QueryContext`，构造 `InsertStatement`，调用 `query_context_ptr->QueryStatement(insert_statement.get())`。 | `std::variant` 返回值与宏 `GET_QUERY_CONTEXT`；`std::make_unique`。 |
| 4 | `src/main/query_context_impl.cpp:125`、`187`、`596` | `QueryStatementInternal`、`BeginTxn`、`NewTxnManager::BeginTxnShared`（`src/storage/new_txn/new_txn_manager_impl.cpp:101`） | 开启一个类型为追加的写事务，分配事务号和开始时间戳。 | 事务的开始时间戳；`std::shared_ptr<NewTxn>`。 |
| 5 | `src/planner/logical_planner_impl.cpp:277-286`；`src/executor/physical_planner_impl.cpp:205`、`493-506`；`src/executor/fragment_builder_impl.cpp:116` | `LogicalPlanner::BuildInsert`、`BuildInsertValue`、`PhysicalPlanner::BuildInsert` | 绑定目标表和各列的值表达式；值类型与列类型不同时包一层 `CastExpression`（`src/planner/logical_planner_impl.cpp:371-377`），缺省的列取默认值；生成 `LogicalInsert` 和 `PhysicalInsert`；整条语句是一个单任务片段。 | 类型转换表达式；默认值填充；计划节点的一对一映射。 |
| 6 | `src/scheduler/task_scheduler_impl.cpp:150-156`、`180-186` | `TaskScheduler::Schedule`、`RunTask` | INSERT 不属于需要并行的语句类型，所以不进工作线程队列，由当前线程直接 `RunTask`，里面调用 `task->OnExecute()`。 | `switch` 的多标签分支；同步执行与异步调度的选择。 |
| 7 | `src/executor/operator/physical_insert_impl.cpp:117-263` | `PhysicalInsert::Execute` | 用 `ExpressionEvaluator` 把每行的值表达式求值到一个 `DataBlock`（第 240-257 行），然后 `new_txn->Append(*table_info_, output_block)`（第 263 行）。 | 列式数据块 `DataBlock` 与 `ColumnVector`；表达式求值；智能指针解引用。 |
| 8 | `src/storage/new_txn/new_txn_data_impl.cpp:456-490`、`494` | `NewTxn::Append`、`AppendInner` | 检查列数和类型，把数据块暂存到事务私有的 `AppendTxnStore`（第 472-473 行）。此时数据还没有进入表，其他事务看不到。 | 事务私有写集；`static_cast` 向下转型；提前返回 `Status`。 |
| 9 | `src/main/query_context_impl.cpp:266`、`612-619`；`src/storage/new_txn/new_txn_manager_impl.cpp:322`；`src/storage/new_txn/new_txn_impl.cpp:2041-2095` | `QueryContext::CommitTxn`、`NewTxnManager::CommitTxn`、`NewTxn::Commit` | 取提交时间戳（第 2073 行，`GetWriteCommitTS(shared_from_this())` 同时把事务登记进冲突检测表），把状态改成提交中，调用 `CheckConflict1` 与并发提交的事务做冲突检测（第 2086 行）。有冲突时返回 `TxnConflict`，外层会重试整条语句。 | 提交时间戳的全序；乐观并发控制；`shared_from_this`；状态机。 |
| 10 | `src/storage/new_txn/new_txn_impl.cpp:2097-2106`；`src/storage/new_txn/txn_allocator_impl.cpp:51-97` | `NewTxn::Commit` 里的分配阶段、`TxnAllocator::Process` | 追加类事务要向单线程的分配器申请这批行落在哪个段、哪个块、哪些偏移，提交线程在 `txn_allocator_task->Wait()` 上等待。结果写进 `row_ranges_`。 | 用单线程串行化来避免锁；任务对象加等待通知；段、块、行号的层级。 |
| 11 | `src/storage/new_txn/new_txn_impl.cpp:2120-2121`、`2175-2181`；`src/storage/new_txn/base_txn_store_impl.cpp:363-369` | `NewTxn::PrepareCommit`、`AppendTxnStore::ToWalEntry` | 把写集转换成一条日志项 `WalEntry`，里面有一个 `WalCmdAppendV2` 命令，带着库名、表名、行范围和整个数据块。 | 预写日志的「先记日志再改数据」原则；多态的命令对象；`std::make_shared`。 |
| 12 | `src/storage/new_txn/new_txn_impl.cpp:2134-2139`；`src/storage/new_txn/new_txn_manager_impl.cpp:286-319`；`src/storage/wal/wal_manager_impl.cpp:129-134` | `NewTxnManager::SendToWAL`、`WalManager::SubmitTxn` | 管理器持锁把事务按提交时间戳的顺序放进等待表，只把「前面没有空洞」的连续一段事务批量送进日志队列。提交线程随后在条件变量上等待下半部完成（第 2138-2139 行）。 | `std::lock_guard`；有序映射 `std::map` 保序；条件变量带谓词等待；生产者消费者队列。 |
| 13 | `src/storage/wal/wal_manager_impl.cpp:258-364`；`src/storage/wal/wal_entry_impl.cpp:2169`、`2193-2210`；`src/storage/io/local_file_handle_impl.cpp:80-86`、`148-153` | `WalManager::NewFlush`、`WalEntry::WriteAdv`、`LocalFileHandle::Append`、`LocalFileHandle::Sync` | 日志线程一次取出整批事务（第 264 行），逐个序列化到缓冲区并 `write` 到日志文件（第 319-330 行），整批写完后只做一次 `fsync`（第 350 行）。这就是组提交。日志项头部带 CRC32 校验和。主节点还会把同一份缓冲交给集群管理器复制给从节点（第 332-337、355-357 行）。 | 二进制序列化与指针前移的写法；CRC 校验；`write` 与 `fsync` 的区别；组提交；主从日志复制。 |
| 14 | `src/storage/wal/wal_manager_impl.cpp:360-362`；`src/storage/wal/bottom_executor_impl.cpp:32-58`；`src/storage/new_txn/new_txn_impl.cpp:4570-4608` | `BottomExecutor` 的执行线程、`NewTxn::CommitBottom` | 落盘之后把事务交给下半部执行器。它的线程取出事务调用 `CommitBottom`，后者遍历日志命令，对 `APPEND_V2` 调用 `CommitBottomAppend`。 | 捕获队列的 lambda 作为线程函数；空指针作为停止信号；`switch` 按命令类型分派。 |
| 15 | `src/storage/new_txn/new_txn_data_impl.cpp:1815-1914`、`922` | `NewTxn::CommitBottomAppend`、`AppendInBlock` | 按第 10 跳分配好的行范围，把数据块逐段拷进各个块的列文件对应的缓冲对象里（第 1909 行调用 `AppendInBlock`，后者对每列调用 `AppendInColumn`），并在块的版本文件里追加一条「提交时间戳、行数」记录（`block_version->Append(commit_ts, block_offset + append_rows)`，第 956 行），使这些行从提交时间戳起可见。写满一个段时把它标记为封存，并触发粗过滤器构建和内存索引转储（第 1920-1931 行）。 | 缓冲管理器与缓冲句柄；列式追加；多版本并发控制里的行可见性。 |
| 16 | `src/storage/new_txn/new_txn_data_impl.cpp:1914`；`src/storage/new_txn/new_txn_index_impl.cpp:733`、`908-913`、`950-956` | `NewTxn::AppendIndex` | 对表上的每个索引更新内存索引：全文索引调用 `memory_indexer->AsyncInsert`（异步，返回信号量），HNSW 索引调用 `memory_hnsw_index->InsertVecs`。 | 内存索引与磁盘索引分块的两级结构；异步任务加信号量；按索引类型分派。 |
| 17 | `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm:151-189`；`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:372-378`、`390-412` | `HnswHandler::InsertVecs`、`KnnHnswBase::InsertVecs`、`StoreData`、`Build` | 先把向量追加进向量存储，再对每个新顶点调用 `Build`：给顶点加独占锁，随机生成层数，从入口点逐层下降，在每层搜索候选并用启发式规则选出最多 M 个邻居，同时回填反向边。 | HNSW 的插入算法；每顶点读写锁；随机层数的指数分布；线程池并行构建。 |
| 18 | `src/storage/new_txn/new_txn_impl.cpp:4603-4608`、`4611-4621`、`2140-2142`；`src/storage/new_txn/new_txn_manager_impl.cpp:416` | `NewTxn::CommitBottom` 的收尾、`NewTxnManager::CommitBottom`、`NewTxn::NotifyTopHalf`、`NewTxn::PostCommit` | 把待提交的元数据键写进键值存储并提交 RocksDB 事务，然后置位 `commit_bottom_done_` 并唤醒提交线程。提交线程执行 `PostCommit`，把状态改为已提交并返回成功。 | RocksDB 事务；条件变量通知；两个线程之间的交接；事务状态机的终态。 |

## 9. 生成代码：需要掌握什么，不需要学什么（I-GEN）

| 编号 | 需要掌握的生成机制和接口用法 | 证据位置 | 说明 |
|---|---|---|---|
| I-GEN-01 | flex 与 bison 的调用命令 | `src/parser/generate_parser.sh:1-2` | `flex -di --reentrant --bison-bridge --bison-location -Cem -olexer.cpp --header-file=lexer.h -Psql lexer.l` 和 `bison -Wall -v -oparser.cpp --defines=parser.h parser.y`。选项含义是：可重入扫描器、与 bison 共享语义值和位置、符号前缀改为 `sql`。 |
| I-GEN-02 | 生成结果直接提交进仓库，构建时不再生成 | `src/parser/CMakeLists.txt:3`、`17-21` | 调用生成脚本的 `execute_process` 被注释掉了，`parser.cpp` 等文件被当作普通源文件编译。修改语法后必须手工运行 `generate_parser.sh` 并提交生成结果。构建镜像里装有 flex 和 bison（`scripts/Dockerfile_infinity_builder_ubuntu22:25`）。 |
| I-GEN-03 | 三套语法各自的用途 | `src/parser/parser.y`（4487 行）、`expression_parser.y`（783 行）、`search_parser.y`（199 行） | 第一套是完整 SQL；第二套只解析单个表达式，供 SDK 传来的过滤条件字符串使用；第三套解析全文检索的查询串，用的是 bison 的 C++ 骨架和 flex 的 C++ 扫描器（`flex -+`），所以多一个 `location.hh` 和 `FlexLexer.h`。 |
| I-GEN-04 | 解析器的对外接口 | `src/parser/sql_parser.cpp:29-42` | 使用者只需要知道 `SQLParser::Parse(sql_text, result)`，以及它内部的四步：`sqllex_init`、`sql_scan_string`、`sqlparse`、`sqllex_destroy`。 |
| I-GEN-05 | 生成后的手工修补 | `src/parser/generate_parser.sh:10-13` | 三条 `sed` 命令把 `yy_input_file` 改名，原因是与模块里的名字冲突。 |
| I-GEN-06 | Thrift 接口定义与代码生成 | `thrift/infinity.thrift`（948 行）、`thrift/peer_server.thrift`（125 行），`tools/generate_rpc_code.py:41-52` | 一份接口定义同时生成 C++ 服务端代码（`src/network/infinity_thrift/`）、Python 客户端代码（`python/infinity_sdk/infinity/remote_thrift/`）和 Go 客户端代码。生成器版本是 Thrift 0.24.0（`src/network/infinity_thrift/InfinityService.h:2`）。 |
| I-GEN-07 | Thrift 生成代码的使用方式 | `src/network/thrift_server_impl.cpp:46-50`、`107-108`，`src/network/infinity_thrift_service_impl.cpp:327` | 自写代码继承生成的接口类 `InfinityServiceIf`，实现形如 `void Insert(CommonResponse &response, const InsertRequest &request)` 的成员函数，再把它包进 `InfinityServiceProcessorFactory` 交给服务端。 |
| I-GEN-08 | CMake 生成的模块源文件 | `src/CMakeLists.txt:1`，`src/bin/compilation_config.cppm.in` | `compilation_config.cppm` 是配置阶段的产物，不要手工编辑。 |

无需逐行学习的机器生成内容有两组。第一组是 `src/parser/` 下的 `parser.cpp`（10444 行）、`parser.h`、`lexer.cpp`（4298 行）、`lexer.h`、`expression_parser.cpp`、`expression_parser.h`、`expression_lexer.cpp`、`expression_lexer.h`、`search_parser.cpp`、`search_parser.h`、`search_lexer.cpp`、`location.hh`，合计约 2.8 万行。第二组是 `src/network/infinity_thrift/` 和 `src/network/peer_server_thrift/` 下的 8 个文件，合计 56330 行。第 4.1 节里 `goto`（906 行）、`#define` 和 `thread_local` 的一部分计数来自第一组文件，不代表项目的手写风格。

## 10. 理解 Infinity 必需、但源码没有直接讲解的前置知识（I-PRE）

这一节列的是源码默认读者已经会的东西。源码里只有用法，没有解释；读者不会这些，就看不懂对应的代码。第三列给出需要它的代码位置，位置都来自前面各节已经核对过的条目。

| 编号 | 前置知识 | 需要它的代码 | 为什么需要 | 领域 |
|---|---|---|---|---|
| I-PRE-01 | 翻译单元、声明与定义的分离、单一定义规则、链接过程 | 全部 729 个分区接口文件和 589 个实现单元（见 I-MOD 各条） | 模块把接口和实现分成两类文件，不懂传统的编译与链接模型就无法理解模块解决了什么问题，也看不懂链接错误。 | C++基础 |
| I-PRE-02 | 头文件与宏在模块里的处理方式（全局模块片段） | `src/common/third_party.cppm`（I-MOD 中的封装条目） | 第三方库仍然是头文件，宏不能跨模块导出，所以要先在全局模块片段里包含，再用 `using` 重新导出。 | 模块 |
| I-PRE-03 | 编译器、标准库、构建工具三者的版本配合 | 顶层 `CMakeLists.txt`（I-CMK-01 到 I-CMK-10） | `import std;` 需要 Clang、libstdc++ 和 CMake 同时支持，源码只写了版本下限，没有解释原因。 | 构建 |
| I-PRE-04 | 模块依赖扫描与 Ninja 动态依赖 | 顶层 `CMakeLists.txt` 里强制使用 Ninja 的检查和 `FILE_SET ... TYPE CXX_MODULES` | 模块的编译顺序要先扫描源码才知道，所以只有支持动态依赖的生成器可用。 | 构建 |
| I-PRE-05 | 静态链接、链接顺序、符号可见性 | 顶层 `CMakeLists.txt` 的链接选项与 `src/CMakeLists.txt` 的 `target_link_libraries` | 可执行文件静态链接几十个库，链接失败时需要自己判断缺哪个符号。 | 构建 |
| I-PRE-06 | vcpkg 清单模式、triplet（目标平台三元组）与工具链文件 | `vcpkg.json` 和自定义 triplet（I-CMK 中的 vcpkg 条目） | 第三方库的版本和编译选项都在这里决定。 | 构建 |
| I-PRE-07 | 值类别、移动语义、完美转发 | `src/storage/buffer/buffer_handle_impl.cpp:46`（I-BUF-11）、`src/function/cast/embedding_cast.cppm:247`（I-FUN 条目） | 句柄类靠移动构造转移所有权，模板里大量使用转发引用。 | C++语法 |
| I-PRE-08 | 智能指针的所有权模型，以及裸指针何时仍然合理 | `src/parser/statement/select_statement.h:56`、`src/planner/bind_context.cppm:74` | 语法树用裸指针加手写析构，计划树用 `shared_ptr`，算子树用 `unique_ptr`，三种风格并存。 | 内存管理 |
| I-PRE-09 | 对象内存布局、对齐、平凡可拷贝类型、严格别名规则 | `src/storage/wal/wal_entry_impl.cpp:2195`（I-WAL-04）、`src/storage/new_txn/new_txn_data_impl.cpp:955`（I-MVCC-08）、`src/parser/type/complex/varchar.h:55` | 源码直接对结构体做 `memcpy` 和 `reinterpret_cast`，这只对特定类型是安全的。 | 内存管理 |
| I-PRE-10 | 位运算、掩码、向上取整到对齐边界的写法 | `src/storage/persistence/persistence_manager_impl.cpp:178`（I-IO-02）、`src/storage/new_txn/new_txn_data_impl.cpp:1006`（I-STO-15） | 位图、行号拆分、对齐计算都直接用位运算写出。 | 位运算 |
| I-PRE-11 | IEEE 754 浮点数的位表示 | `src/planner/optimizer/index_scan/filter_expression_push_down_helper_impl.cpp:514` | 把浮点数的位模式翻转符号位后当整数排序，不懂浮点格式就无法判断它是否正确。 | 数值表示 |
| I-PRE-12 | 模板实例化、全特化、依赖名、SFINAE 与 concept 的关系 | `src/function/scalar_function.cppm:67`、`src/function/aggregate_function.cppm:70`、I-TPL 各条 | 函数框架靠模板实例化生成每种类型组合的执行函数。 | 模板与泛型 |
| I-PRE-13 | 异常安全与栈展开，析构函数不能抛异常 | `src/storage/buffer/buffer_handle_impl.cpp:67`（I-BUF-12）、`src/main/query_context_impl.cpp` 第 116 到 270 行 | 可恢复错误以异常的形式一路抛到查询入口统一捕获，中间每一层都依赖 RAII 释放资源。 | 异常 |
| I-PRE-14 | 互斥锁、条件变量、虚假唤醒、死锁与锁顺序 | `src/common/blocking_queue.cppm`、`src/storage/new_txn/new_txn_manager_impl.cpp:458`（I-TXN-18） | 调度、日志、后台任务全部建立在阻塞队列和条件变量上。 | 并发 |
| I-PRE-15 | 原子操作、内存序、比较并交换 | I-CON 中的原子条目，`src/storage/column_vector/column_vector.cppm:93` | 源码显式指定 `memory_order`，没有解释各个取值的含义。 | 并发 |
| I-PRE-16 | CPU 缓存、缓存行、预取、伪共享 | `src/storage/knn_index/knn_diskann/inner/diskann_mem_data_store.cppm:137` 的 `simd_prefetch<_MM_HINT_T0>`，以及 `src/common/simd/search_top_1_sgemm.cppm:67` | 预取指令按 64 字节的缓存行步长发出，向量数据按对齐后的维度连续存放，这些都是为缓存命中率设计的。HNSW 的搜索循环也在展开邻居前分批预取向量（`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm:185`），步长按一级缓存大小除以向量字节数计算。 | 体系结构 |
| I-PRE-17 | SIMD 指令集、x86-64 微架构级别、运行时 CPU 特性检测 | `src/storage/knn_index/knn_hnsw/dist_func_l2.cppm` 第 63 到 90 行、I-SIMD 各条、I-CMK 中的 `-march` 条目 | 距离计算按 CPU 能力选不同的实现，ARM 上靠 SIMDe 映射。 | 体系结构 |
| I-PRE-18 | POSIX 文件接口：`open`、`read`、`write`、`fsync`、`mmap`、`rename` 的语义 | `src/storage/io/virtual_store_impl.cpp:131`（I-IO-06）、`src/storage/io/local_file_handle_impl.cpp:101` 和第 153 行、I-BUF-15 | 日志的持久性取决于 `fsync` 的保证，先写临时文件再改名是原子替换的惯用做法。 | 操作系统 |
| I-PRE-19 | 线程、绑核、信号处理、守护进程 | `src/scheduler` 的工作线程（I-SCH 各条）、`src/bin` 的进程入口（I-MAIN 各条） | 调度器每个核一个线程并绑定 CPU。 | 操作系统 |
| I-PRE-20 | TCP 套接字、字节序、定长头加变长体的协议帧 | `src/network` 的 PG 协议处理（I-NET 各条） | PostgreSQL 线协议要手工解析消息类型和长度。 | 网络 |
| I-PRE-21 | 远程过程调用与接口描述语言（Thrift） | `thrift/infinity.thrift` 及其生成代码（I-GEN 各条） | 主要的客户端接口由 Thrift 生成，读者要先会看 `.thrift` 文件。 | 网络 |
| I-PRE-22 | 正则文法、上下文无关文法、LALR(1) 分析、移进与归约冲突 | `src/parser/lexer.l`、`src/parser/parser.y`（I-PAR-01 到 I-PAR-25 附近各条） | flex 和 bison 的输入文件只有规则，没有理论说明。 | 编译原理 |
| I-PRE-23 | 关系代数、SQL 各子句的逻辑执行顺序、连接算法 | `src/planner/query_binder_impl.cpp`、`src/planner/bound_select_statement_impl.cpp`（I-PLN 各条） | 绑定器按固定顺序处理各子句，计划节点对应关系代数算子。 | 数据库理论 |
| I-PRE-24 | 关联子查询与去关联 | `src/planner/subquery/subquery_unnest_impl.cpp:359`、`dependent_join_flattener_impl.cpp:109` | 源码直接实现了依赖连接下推，没有引用出处或解释。 | 数据库理论 |
| I-PRE-25 | 火山模型、向量化执行、推模型与管线 | `src/executor` 与 `src/scheduler`（I-EXE、I-SCH 各条） | 算子按数据块批量处理，计划被切成片段后并行执行。 | 数据库理论 |
| I-PRE-26 | 事务的 ACID、隔离级别、多版本并发控制、快照隔离、写写冲突 | `src/storage/catalog/meta/block_version_impl.cpp`（I-MVCC 各条）、`src/storage/new_txn/new_txn_manager_impl.cpp:787` | 可见性判定只有几行比较，背后的规则需要读者自己知道。 | 数据库理论 |
| I-PRE-27 | 预写日志、组提交、检查点、崩溃恢复的重放 | `src/storage/wal/wal_manager_impl.cpp` 第 258 到 364 行和第 649 到 725 行（I-WAL 各条） | 源码里先写日志再改数据的顺序、检查点截断日志的条件都没有解释。 | 数据库理论 |
| I-PRE-28 | LSM 树与 RocksDB 的基本用法（快照、迭代器、合并算子、事务） | `src/storage/catalog/kv_store_impl.cpp`（I-KV 各条） | 全部元数据存在 RocksDB 里，键的前缀设计依赖有序扫描。 | 数据库理论 |
| I-PRE-29 | 缓冲池与最近最少使用淘汰 | `src/storage/buffer/buffer_manager_impl.cpp`（I-BUF 各条） | 缓冲对象的状态机建立在这个模型上。 | 数据库理论 |
| I-PRE-30 | 列式存储、空值位图、字典与变长数据的存法 | `src/storage/column_vector`（I-STO 各条） | 列向量的布局决定了所有算子和函数的写法。 | 数据库理论 |
| I-PRE-31 | 向量检索基础：距离度量、近似最近邻、召回率、HNSW 与 IVF 的原理、乘积量化 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` 第 119 到 200 行和第 312 到 430 行 | 源码是论文算法的实现，参数 `M`、`ef_construction`、`ef` 的含义要从论文里来。 | 检索理论 |
| I-PRE-32 | 全文检索基础：倒排索引、分词、BM25 打分、跳表与块压缩 | `src/storage/invertedindex` 与 `src/common/analyzer` | 倒排表的格式和打分公式都没有在源码里推导。 | 检索理论 |
| I-PRE-33 | 稀疏向量检索与多向量检索（迟交互模型）的基本思想 | `src/storage/knn_index/sparse`、`src/storage/knn_index/emvb` | BMP、EMVB、PLAID 都来自近年的论文。 | 检索理论 |
| I-PRE-34 | 多路召回的结果融合（倒数排名融合 RRF 等） | `src/parser/parser.y:3411` 的 FUSION 语法和执行层的融合算子 | 融合算子只有公式的实现。 | 检索理论 |
| I-PRE-35 | 对象存储（S3 协议）与本地文件系统的差别 | `src/storage/io/virtual_store_impl.cpp:555`（I-IO-05）、`src/storage/persistence`（I-IO-01 到 I-IO-04） | 对象不能原地修改，所以才有把小文件拼成大对象的持久化管理器。 | 存储系统 |
| I-PRE-36 | 复制、主从角色、日志同步 | `src/storage` 与 `src/main` 的集群代码（I-CLU 各条） | 集群代码假定读者知道主节点、从节点、学习节点的分工。 | 分布式 |
| I-PRE-37 | 单元测试框架的夹具、参数化测试，以及 sqllogictest 的文件格式 | `src/unit_test`、`test/sql`（I-TST 各条） | 测试代码大量使用 `TEST_P` 与夹具继承。 | 测试 |
| I-PRE-38 | sanitizer 的用途与报告的读法，核心转储与调试器 | I-CMK 中的 sanitizer 条目 | 构建脚本提供了开关，没有说明如何解读报告。 | 调试 |
| I-PRE-39 | Linux 命令行、Shell 脚本、Docker | `tools/`、`scripts/Dockerfile_infinity_builder_ubuntu22` 等构建镜像文件 | `scripts/` 下提供的构建镜像都是 Linux 发行版（Ubuntu 22 与 OpenCloudOS），构建和测试脚本都是 Shell 与 Python 脚本。 | 工程环境 |
| I-PRE-40 | Python 基础与 pytest | `python/` 下的客户端与测试 | 端到端测试主要用 Python 编写。 | 工程环境 |

## 11. 知识点数量统计

统计方法是数报告里以 `| I-` 开头的表格行，再加上第 6.6 节以 `- **I-ADV-` 开头的列表项，按编号前缀分组。编号没有重复。全部知识点共 749 条。

| 领域 | 编号前缀 | 各前缀条数 | 小计 |
|---|---|---|---|
| 构建系统 | I-CMK | 40 | 40 |
| 模块组织 | I-MOD | 14 | 14 |
| C++ 语言特性、模板、错误处理、内存、并发 | I-LANG、I-TPL、I-ERR、I-MEM、I-CON | 25、20、10、10、16 | 81 |
| 索引与检索代码里的高难度写法 | I-ADV | 32 | 32 |
| SIMD | I-SIMD | 26 | 26 |
| 解析与类型系统 | I-PAR、I-TYP | 56、18 | 74 |
| 绑定、计划与优化器 | I-PLN、I-OPT | 26、15 | 41 |
| 表达式与函数 | I-EXP、I-FUN | 5、25 | 30 |
| 执行与调度 | I-EXE、I-SCH | 26、18 | 44 |
| 进程入口、网络与集群 | I-MAIN、I-NET、I-CLU | 14、17、9 | 40 |
| 存储布局、多版本与事务 | I-STO、I-MVCC、I-TXN | 16、11、18 | 45 |
| 预写日志与恢复 | I-WAL | 26 | 26 |
| 元数据、缓冲、文件读写与后台任务 | I-KV、I-BUF、I-IO、I-BG | 15、15、6、9 | 45 |
| 向量索引、量化、稀疏检索 | I-IDX、I-QNT、I-SPA | 68、17、9 | 94 |
| 全文检索、二级索引、融合排序 | I-FTS、I-SEC、I-FUS | 41、9、6 | 56 |
| 测试 | I-TST | 13 | 13 |
| 生成代码 | I-GEN | 8 | 8 |
| 前置知识 | I-PRE | 40 | 40 |
| 合计 | | | 749 |

## 12. 证据核对方法与结果

- **核对方法。** 我用一段 Python 脚本逐行解析本报告的知识点表。凡是「证据位置」一列是单个 `路径:行号`、且「代码片段」一列以反引号片段开头的行，脚本都会读出快照里该文件的该行，检查片段是不是这一行的子串。
- **核对结果。** 最后一次运行的结果是 539 条匹配，0 条不匹配。早先一次运行发现过 3 条不匹配（I-CMK-16、I-LANG-14、I-TPL-15），原因是我在片段里用了省略号，已经改成源码原文。
- **脚本没有覆盖的行有 178 条。** 这些行的证据列是多个位置、行号区间或者文字说明，包括第 9 节的生成代码表、第 10 节的前置知识表，以及第 2 到第 4 节和第 6.3 节里的一部分条目。这些行的行号是写作时用 `grep -n` 或带行号读取逐条看过的，没有再用脚本复核。
- **第 6.6 节的列表项。** 其中形如「`路径:行号` 的 `片段`」的 23 处引用用同样的办法核对过，全部匹配。只给出行号而没有给出片段的引用没有用脚本核对。
- **第 5 节的叙述性文字和第 8 节的调用链。** 这两部分里的行号区间来自阅读时的记录，没有逐条用脚本复核。第 5.2 节和第 5.5 节的叙述由我派出的两个只读子代理阅读源码后给出，我核对了它们给出的全部表格证据，没有重新通读它们读过的每个文件。
- **没有做的事。** 我没有在本机编译或运行 Infinity，也没有运行它的任何测试，所以报告里关于运行时行为的说法都来自读代码，不是来自实测。第 6.6 节里 I-ADV-03 关于 `requires` 不起约束作用的判断是按语言规则做的推断，没有经过编译验证。

