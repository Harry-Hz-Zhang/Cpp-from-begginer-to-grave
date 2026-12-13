# Hector 知识点清单（从源码独立提取）

本清单只依据 Hector 仓库的真实源码写成，没有参考任何学习项目的章节。它回答一个问题：一个人要读懂 Hector 并能参与开发，需要掌握哪些知识点。每条知识点都带有可以在仓库里找到的证据位置。

## 0. 版本、范围与方法

### 0.1 选取的版本

| 项目 | 取值 |
| --- | --- |
| 分支 | `origin/feature/c5-persistence-next` |
| 完整 SHA | `1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287` |
| 提交时间 | 2026-12-12 18:40:54 +0800 |
| 提交标题 | `feat(eval): compare reranking and hybrid retrieval and cover client and service paths` |
| 只读快照 | `/tmp/cpp-review-refs/hector/`（143 个文件，与 `git ls-tree -r 1e2c714` 的文件数一致） |

以上 SHA 与时间由我在原始仓库用只读命令 `git show -s --format='%H %ci %s'` 复核过。原始仓库没有做任何 checkout 或修改。

### 0.2 选择依据与分支差异

选这个分支的原因是它在全部远程分支里提交时间最新，并且功能范围最完整。远程共有五个分支：`main`、`feature/c2-hnsw-next`、`feature/c5-persistence-next`、`feature/20261115-vector-db`、`docs/20261120-proto-comments`。我实际比较了前三个。

| 对比 | 实测结果（`git diff --stat`） | 对知识点范围的影响 |
| --- | --- | --- |
| c5 相对 `origin/main`（`8c21853`，2026-12-12 12:50:15） | 多 9 个提交，68 个文件变化，新增 4278 行，删除 223 行 | main 上没有 HNSW 图索引、int8 标量量化、倒排索引与 WAND、快照（即检查点）、带 CRC32C 的 WAL 第二版格式、按大小切分日志段、mmap 读快照、并行建图。因此 main 也没有 `std::thread` 建图、分条锁、`thread_local`、`std::barrier`、`std::promise` 等并发知识点。 |
| c5 相对 `origin/feature/c2-hnsw-next`（`a254cbd`，2026-12-12 18:18:38） | 多 3 个提交，51 个文件变化，新增 2098 行，删除 203 行 | c2 已有 HNSW 与评测工具，但没有 int8 量化、倒排索引、快照、WAL 的 CRC 与分段回收，也没有 Python 混合检索评测。 |

c5 在 main 之上的 9 个提交按从新到旧依次是：`1e2c714` 评测重排与混合检索；`6f4b286` 恢复活索引、切换重建图、支持 int8 与倒排检索；`f0764d6` WAL 段校验和、先发布快照再回收日志；`a254cbd` 评审后清理；`87cb4ba` 选择性过滤走精确评分、对存活行重建 HNSW；`b21345c` 显式拓宽 HNSW 有符号层级；`9f58d05` 离线并行 HNSW 建图；`6efb728` HNSW 尺寸与哈希移位显式化；`45c1f30` HNSW 检索、数据库集成与评测工具。

结论是：如果学习项目以 main 为准，会漏掉本清单中 H-DB、H-CON、H-MEM 三个领域里大约三分之一的条目。

### 0.3 已检查范围

快照内 143 个文件、26656 行全部打开读过。其中 137 个文件是逐行通读，6 个文件属于基准结果数据，处理方式见下一小节。

| 目录 | 文件数 | 行数 | 内容 |
| --- | ---: | ---: | --- |
| 仓库根 | 6 | 383 | `CMakeLists.txt`、`CMakePresets.json`、`.clang-format`、`.clang-tidy`、`.gitignore`、`README.md` |
| `cmake/` | 5 | 211 | 依赖、分层检查、消毒器、质量目标、`.gitignore` 检查脚本 |
| `proto/` | 2 | 161 | `hector.proto` 与代码生成步骤 |
| `src/common` | 11 | 742 | 基础类型、位图、字节流、状态宏 |
| `src/distance` | 5 | 278 | 距离函数（标量、自动向量化、NEON）、int8 量化 |
| `src/index` | 12 | 1103 | Flat、HNSW、倒排、Top-K |
| `src/storage` | 5 | 743 | WAL 接口与文件实现、快照读写 |
| `src/core` | 16 | 2851 | 引擎、目录、表、列存、过滤、融合、WAL 编解码 |
| `src/server` | 8 | 883 | gRPC 服务、proto 转换、`hectord` 入口 |
| `tests/` | 39 | 6638 | 七个子目录的单元测试、集成测试、构建测试 |
| `bench/` 顶层 | 9 | 1014 | 基准、评测工具、冒烟脚本 |
| `bench/hybrid`、`bench/scripts` | 7 | 532 | Python 评测与数据准备脚本 |
| `bench/results` | 6 | 10233 | 两份报告与四份基准 JSON |
| `clients/python` | 11 | 880 | Python 客户端、演示、测试 |

按类型统计：`.cpp` 61 个共 11864 行，`.cppm` 20 个共 1464 行，`.h` 6 个共 436 行，`CMakeLists.txt` 18 个共 408 行，`.cmake` 7 个共 377 行，`.py` 12 个共 1272 行，`.proto` 1 个共 125 行。

### 0.4 未检查或未逐行阅读的范围

1. `bench/results/` 下四个 JSON（`c1-simd-distance.json` 2532 行，`cpp-packages-baseline.json`、`cpp-packages-llvm.json`、`cpp-packages-modules.json` 各 2514 行）是 Google Benchmark 的机器输出。我只用脚本确认了它们的结构：顶层有 `context` 与 `benchmarks` 两个键，每个文件 156 条记录。没有逐行阅读。
2. 构建目录里的生成代码不在仓库内，我没有看到实物。这包括 `hector.pb.h`、`hector.pb.cc`、`hector.grpc.pb.h`、`hector.grpc.pb.cc`，以及 Python 端的 `clients/python/hector_client/_gen/`。清单里关于生成类用法的条目，来自手写代码对它们的调用。
3. 通过 FetchContent 下载的 GoogleTest、Google Benchmark、spdlog 源码，以及 Homebrew 安装的 abseil、protobuf、gRPC 源码，没有阅读。
4. 没有运行任何构建或测试。清单里所有“测试覆盖了某行为”的说法来自测试源码，而不是运行结果。
5. 远程分支 `feature/20261115-vector-db` 与 `docs/20261120-proto-comments` 没有比较内容。
6. 任务要求阅读的 `helm-workflow-chat-style/references/chat-style-constitution.md` 在本机不存在，该技能目录下只有 `SKILL.md`，我按 `SKILL.md` 的要求写作。

### 0.5 证据的写法

证据位置写成“相对仓库根的路径:行号”。行号在写入前用 `grep -n` 对快照复核过。少数条目只写函数名而不写行号，表示我读过该函数但没有单独复核行号。表格中的 `\|` 表示代码里的竖线字符。

任务说明里举例但源码中**没有出现**的内容，统一列在第 16 节，避免审核时误判为遗漏。

---

## 1. 基础语法与细小语法（H-SYN）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-SYN-01 | 作用域解析符 `::` 的三种用法 | `src/storage/file_wal_impl.cpp:453`；`src/storage/file_wal_impl.cpp:229`；`src/common/status.h:13` | 类外定义成员 `FileWal::Append`；以 `::open`、`::fsync` 显式调用全局命名空间里的 POSIX 函数；宏里写 `::absl::Status` 保证从全局开始查找。 | 语法 |
| H-SYN-02 | 嵌套命名空间的简写 | `src/server/hector_service.h:17` | `namespace hector::server {`，结尾有 `} // namespace hector::server` 注释。 | 语法 |
| H-SYN-03 | 匿名命名空间 | `src/common/bitmap_impl.cpp:17` | `namespace {` 里的函数与常量只在本文件可见，相当于文件级私有。 | 语法 |
| H-SYN-04 | `.`、`->` 与解引用 `*` 的连用 | `src/server/main.cpp:78`；`src/core/table_impl.cpp:566` | `HectorServiceImpl service(**engine);` 第一个 `*` 从 `StatusOr` 取出 `unique_ptr`，第二个 `*` 取出 `Engine`。`&*allow` 先从 `optional` 取值再取地址。 | 语法 |
| H-SYN-05 | 成员函数末尾的 `const` | `src/common/common.cppm:23` | `bool Allows(RowId id) const;` 表示该函数不修改对象。 | 语法 |
| H-SYN-06 | 一行里多个 `const` 的含义 | `src/distance/distance.cppm:15`；`src/common/bitmap.cppm:32`；`tests/server/hectord_cli_test.cpp:36` | `const float *a` 是指向常量的指针；`const std::function<void(size_t)> &fn` 是常量引用；`constexpr const char *kHectordPath` 同时限定指针与所指内容。 | 语法 |
| H-SYN-07 | 嵌套尖括号的阅读 | `src/storage/storage.cppm:64`；`src/core/columns.cppm:45`；`src/common/concurrent_bitmap_impl.cpp:117` | `absl::StatusOr<std::unique_ptr<Wal>>`；`std::unique_ptr<std::unique_ptr<float[]>[]>`；`std::vector<std::pair<size_t, std::unique_ptr<Words>>>`。需要从里向外读。 | 语法 |
| H-SYN-08 | `using` 的四种用法 | `src/common/types.cppm:12`；`src/storage/file_wal_impl.cpp:42`；`bench/flat_index_bench.cpp:18`；`bench/hector_eval.cpp:32` | 类型别名 `using RowId = uint32_t;`；命名空间别名 `namespace fs = std::filesystem;`；using 声明 `using hector::DenseVectorAccessor;`；using 指令 `using namespace hector;`。 | 语法 |
| H-SYN-09 | 函数指针类型别名 | `src/distance/distance.cppm:15` | `using DistanceFn = float (*)(const float *a, const float *b, size_t dim);` | 语法 |
| H-SYN-10 | `enum class` 与指定底层类型 | `src/common/types.cppm:19`；`src/core/wal_codec.cppm:17` | `enum class MetricType { kL2, kInnerProduct, kCosine };`；`enum class WalRecordType : uint16_t { kCreateDatabase = 1, ...` 让枚举值能直接写进二进制日志。 | 语法 |
| H-SYN-11 | 整数字面量后缀与带类型的花括号初始化 | `src/common/types.cppm:17`；`src/common/bitmap_impl.cpp:47`；`src/storage/storage.cppm:57` | `1U << 24U`；`uint64_t{1} << (i % kBitsPerWord)`；`size_t{64} * 1024 * 1024`。写 `uint64_t{1}` 是为了让移位在 64 位上进行。 | 语法 |
| H-SYN-12 | 十六进制整数、十六进制浮点与数字分隔符 | `src/index/hnsw/hnsw_impl.cpp:26`；`src/index/hnsw/hnsw_impl.cpp:43`；`tests/server/service_integration_test.cpp:637` | `0x9e3779b97f4a7c15ULL`；`0x1p-53` 表示 2 的负 53 次方；`2'000'000U`。 | 语法 |
| H-SYN-13 | 带初始化语句的 `if` | `src/common/byte_stream_impl.cpp:34`；`src/index/flat_sparse_index_impl.cpp:60` | `if (absl::Status status = reader.ReadBytes(bytes); !status.ok()) {`，变量只在这个 `if` 内可见。 | 语法 |
| H-SYN-14 | 结构化绑定 | `src/common/concurrent_bitmap_impl.cpp:144`；`bench/hector_eval.cpp:50`；`src/core/snapshot_impl.cpp:115` | `for (const auto &[index, words] : parsed)`；`auto [ptr, ec] = std::from_chars(...)`。 | 语法 |
| H-SYN-15 | 几种不常见的 `for` 写法 | `src/index/hnsw/hnsw_impl.cpp:213`；`src/distance/metric_neon_impl.cpp:26`；`bench/hector_eval.cpp:439` | 无限循环 `for (;;)`；省略初始化的 `for (; i + 16 <= dim; i += 16)`；在初始化位置声明变量的 `for (std::string width; std::getline(widths, width, ',');)`。 | 语法 |
| H-SYN-16 | 对枚举做 `switch`，`case` 带花括号块与贯穿 | `src/core/engine_impl.cpp:123`；`src/core/engine_impl.cpp:139`；`src/core/schema_impl.cpp:148` | `case WalRecordType::kCreateDatabase: {` 用花括号给分支内的变量划定作用域；`kInsert` 与 `kUpsert` 两个 `case` 连写共用一段代码；读磁盘字节时带 `default:` 处理未知值。 | 语法 |
| H-SYN-17 | 指定初始化（C++20） | `src/storage/file_wal_impl.cpp:197`；`src/core/engine_impl.cpp:278`；`src/core/snapshot_impl.cpp:82` | `ScanResult result{.next_lsn = first};`；`return WriteResult{.affected = affected, .lsn = lsn};`；实参位置直接写 `{.max_rows = max_rows}`。 | 语法 |
| H-SYN-18 | 默认实参 | `src/storage/storage.cppm:64`；`bench/eval_io.cppm:20` | `const FileWalOptions &options = {}`；`size_t max_rows = SIZE_MAX`。 | 语法 |
| H-SYN-19 | 未命名参数与注释里的参数名 | `src/server/hector_service.cpp:91`；`src/index/flat_sparse_index_impl.cpp:52`；`src/core/engine_impl.cpp:361` | `grpc::ServerContext * /*context*/` 表示参数不用但签名必须保留；调用处写 `/*upsert=*/false` 说明布尔实参的含义。 | 语法 |
| H-SYN-20 | 四种显式类型转换 | `src/common/byte_stream_impl.cpp:27`；`src/storage/byte_io_impl.cpp:14`；`src/core/snapshot_impl.cpp:108`；`src/storage/file_wal_impl.cpp:333` | `static_cast` 做数值转换；`reinterpret_cast<const char *>(data.data())` 把字节指针当字符指针；`dynamic_cast<const HnswIndex *>` 运行时判断真实类型；`static_cast<void>(std::fclose(file_))` 表示有意丢弃返回值。 | 语法 |
| H-SYN-21 | 位运算与复合赋值 | `src/common/bitmap_impl.cpp:47`；`src/common/bitmap_impl.cpp:54`；`src/common/bitmap_impl.cpp:89`；`src/index/hnsw/hnsw_impl.cpp:42` | 置位 `\|=`；清位 `&= ~(...)`；清除最低位的 1 用 `word &= word - 1`；`SplitMix64(mixed_seed_ ^ id) >> 11U`。 | 语法 |
| H-SYN-22 | 三目运算符 | `src/common/bitmap_impl.cpp:27`；`src/index/hnsw/hnsw_impl.cpp:232` | `return used == 0 ? ~uint64_t{0} : (uint64_t{1} << used) - 1;` | 语法 |
| H-SYN-23 | 含 `\0` 的字符串字面量与十六进制转义 | `src/storage/file_wal_impl.cpp:46`；`src/storage/file_wal_impl.cpp:47` | `constexpr std::string_view kLegacyHeader("HWAL\1\0", 6);` 必须显式给长度 6，否则遇到 `\0` 就截断。`"\x48\x57\x41\x4C\x02\x00"` 是 `HWAL` 加版本号 2。 | 语法 |
| H-SYN-24 | 原始字符串字面量 | `tests/server/service_integration_test.cpp:339` | `R"(rows[0].fields["emb"]: value is empty)"`，内部的双引号不需要转义。 | 语法 |
| H-SYN-25 | `constexpr` 常量的三种位置 | `src/common/types.cppm:17`；`src/common/bitmap.cppm:74`；`src/server/main.cpp:47` | 命名空间级 `inline constexpr RowId kMaxRowsPerTable`；类内 `static constexpr size_t kBitsPerChunk = 65536;`；`constexpr auto kShutdownGrace = std::chrono::seconds(3);`。 | 语法 |
| H-SYN-26 | 函数内部定义的局部结构体 | `src/index/inverted_impl.cpp:82`；`src/server/proto_convert.cpp:187` | `struct Cursor { ... RowId Id() const { return rest.front().id; } };` 定义在 `Wand` 函数体内。 | 语法 |
| H-SYN-27 | `extern "C"` 与 `extern` 变量声明 | `src/server/main.cpp:40`；`tests/server/hectord_cli_test.cpp:24` | `extern "C" const char *__asan_default_options()` 让消毒器运行时能按 C 名字找到它；`extern char **environ;` 引用系统提供的环境变量表。 | 语法 |
| H-SYN-28 | 函数重载 | `src/distance/distance.cppm:30`；`src/distance/distance.cppm:32` | `GetDistanceFn(MetricType m, DistanceKernel kernel)` 与 `GetDistanceFn(MetricType m)`。 | 语法 |
| H-SYN-29 | 用花括号列表作返回值 | `src/distance/metric_impl.cpp:85`；`src/core/column_store_impl.cpp:83`；`src/server/hector_service.cpp:31` | `return {scale, norm * scale * scale};` 构造 `Int8Params`；`return {chunk + ..., dim_};` 构造 `std::span`；`return {values.begin(), values.end()};` 构造 `vector`。 | 语法 |
| H-SYN-30 | C 结构体的值初始化与 `struct` 关键字前缀 | `src/storage/file_wal_impl.cpp:293`；`src/server/main.cpp:61` | `struct stat info{};` 必须带 `struct`，因为 `stat` 同时是函数名。`{}` 把全部字段清零。 | 语法 |
| H-SYN-31 | 指针算术 | `src/core/column_store_impl.cpp:83`；`src/distance/metric_neon_impl.cpp:69` | `chunk + static_cast<size_t>(id % kChunkRows) * dim_` 计算一行向量的起始地址；`a + i`。 | 语法 |
| H-SYN-32 | `main` 的参数与前置自增 | `src/server/main.cpp:104`；`bench/hector_eval.cpp:72` | `int main(int argc, char **argv)`；`values_[key] = argv[++i];` 先移动下标再取值。 | 语法 |
| H-SYN-33 | 属性 `[[maybe_unused]]` | `bench/distance_kernel_bench.cpp:34` | `for ([[maybe_unused]] auto _ : state)`，循环变量不用也不报警告。 | 语法 |
| H-SYN-34 | 一元负号与解引用的组合 | `src/index/flat_sparse_index_impl.cpp:61` | `SanitizeDistance(-*dot)`：先从 `optional<float>` 取值，再取负，把“内积越大越好”变成“距离越小越好”。 | 语法 |
| H-SYN-35 | `alignas` 指定对齐 | `tests/distance/distance_kernel_test.cpp:142` | `alignas(16) std::array<float, kDim + 2> a{}, b{};`，随后用 `a.data() + 1` 构造未对齐的指针来测试 NEON 加载。 | 语法 |

## 2. 类设计（H-CLS）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-CLS-01 | 抽象基类、纯虚函数、虚析构函数 | `src/common/types.cppm:53`–`63`；`src/storage/storage.cppm:33`–`48` | `virtual ~DenseVectorAccessor() = default;` 与 `virtual std::span<const float> Get(RowId id) const = 0;`。项目里所有接口（`Wal`、`VectorIndex`、`SparseIndex`、`ByteWriter`、`ByteReader`、两个 Accessor）都是这个形态。 | 类设计 |
| H-CLS-02 | `final` 类与 `override` | `src/index/index.cppm:25`；`src/index/index.cppm:31` | `class FlatIndex final : public VectorIndex`；`~FlatIndex() override;`。`.clang-tidy` 第 6 行开启了 `modernize-use-override`，漏写会报错。 | 类设计 |
| H-CLS-03 | 用 `= delete` 禁止拷贝 | `src/common/bitmap.cppm:56`–`57`；`src/core/core.cppm:64`–`65`；`src/storage/file_wal_impl.cpp:337`–`338` | `Engine(const Engine &) = delete;` 与 `Engine &operator=(const Engine &) = delete;`。持有锁、文件或原子变量的类都这样写。 | 类设计 |
| H-CLS-04 | `explicit` 构造函数 | `src/server/hector_service.h:25`；`src/common/bitmap.cppm:20` | `explicit HectorServiceImpl(Engine &engine);`；`explicit Bitmap(size_t size = 0);` 防止整数被隐式转成位图。 | 类设计 |
| H-CLS-05 | 静态工厂函数加私有构造函数 | `src/core/core.cppm:60`；`src/core/core.cppm:102`；`src/core/engine_impl.cpp:101`；`src/core/api.cppm:68` | `static absl::StatusOr<std::unique_ptr<Engine>> Open(...)`。构造可能失败时不抛异常，而是让工厂返回 `StatusOr`。`Schema::Create` 同理。 | 类设计 |
| H-CLS-06 | 构造函数初始化列表与成员声明顺序 | `src/index/hnsw/hnsw_impl.cpp:36`–`37`；`src/core/column_store_impl.cpp:72`–`75` | `level_scale_(1.0 / std::log(config.m))`；`chunks_(std::make_unique<std::unique_ptr<float[]>[]>(chunk_slots_))` 依赖前面已初始化的 `chunk_slots_`，初始化顺序由类内声明顺序决定。 | 类设计 |
| H-CLS-07 | 默认成员初始化 | `src/common/bitmap.cppm:82`；`src/index/hnsw/hnsw.cppm:83`–`84`；`src/core/core.cppm:138` | `std::atomic<size_t> count_{0};`；`int max_level_ = -1;`；`bool failed_ = false;`。 | 类设计 |
| H-CLS-08 | `mutable` 成员 | `src/index/index.cppm:48`；`src/core/core.cppm:144` | `mutable std::shared_mutex mu_;` 让 `const` 的查询函数也能加锁。 | 类设计 |
| H-CLS-09 | `const` 数据成员 | `src/core/table.cppm:107` | `const Schema schema_;` 建表后不再变化，读它不需要加锁。 | 类设计 |
| H-CLS-10 | 引用类型的数据成员 | `src/server/hector_service.h:45` | `Engine &engine_;` 服务对象不拥有引擎，引擎必须比服务活得久（见 H-MEM-18）。 | 类设计 |
| H-CLS-11 | 在析构函数里释放资源（RAII） | `src/storage/file_wal_impl.cpp:333`；`src/core/engine_impl.cpp:52`–`62`；`tests/storage/file_wal_test.cpp:80` | `Engine::~Engine()` 依次同步日志、销毁 WAL、解锁并关闭锁文件。测试里的 `ScopedLogCapture` 在析构时恢复原来的日志器。 | 类设计 |
| H-CLS-12 | 头里声明析构、实现文件里 `= default` | `src/index/index.cppm:18`、`31`；`src/index/flat_index_impl.cpp:23` | 接口单元里只前置声明 `class Int8Codes;`，成员是 `std::unique_ptr<Int8Codes>`。析构函数必须在能看到完整类型的实现文件里生成，所以写成 `FlatIndex::~FlatIndex() = default;`。 | 类设计 |
| H-CLS-13 | 基类提供非虚的便利函数，派生类只实现一个虚函数 | `src/common/byte_stream.cppm:20`–`28`；`src/common/byte_stream_impl.cpp:54` | 派生类只需实现 `WriteBytes`，基类的 `WriteU8`、`WriteU32`、`WriteF32`、`WriteString` 全部建立在它之上。 | 类设计 |
| H-CLS-14 | 嵌套类型的前置声明与类外定义 | `src/index/hnsw/hnsw.cppm:54`；`src/index/hnsw/hnsw_impl.cpp:74` | 类内 `struct BuildLocks;`，实现文件里 `struct HnswIndex::BuildLocks { ... };`，把只在建图时用的锁结构藏在实现里。 | 类设计 |
| H-CLS-15 | 静态成员函数作命名构造 | `src/common/common.cppm:17`；`src/common/row_filter_impl.cpp:11` | `static RowFilter AllowAll(RowId row_count);` | 类设计 |
| H-CLS-16 | 带右值引用限定符的成员函数 | `src/index/top_k.cppm:38`；`src/index/flat_index_impl.cpp:47` | `std::vector<Hit> Take() && {` 只能在即将销毁的对象上调用，调用处写 `return std::move(top).Take();`。 | 类设计 |
| H-CLS-17 | 重载 `operator()` 的函数对象 | `src/server/proto_convert.cpp:187`–`199` | 局部 `struct Visitor` 为 `int64_t`、`float`、`std::string` 等各写一个 `operator()`，再交给 `std::visit`。 | 类设计 |
| H-CLS-18 | `struct` 作纯数据聚合，`class` 作有不变量的对象 | `src/common/types.cppm:25`、`32`；`src/core/api.cppm:27`、`61` | `struct HnswConfig`、`struct Hit`、`struct RowInput` 全部公开成员；`class Schema` 有私有成员与校验。 | 类设计 |
| H-CLS-19 | 继承代码生成器产出的基类 | `src/server/hector_service.h:23`、`35` | `class HectorServiceImpl final : public v1::HectorService::Service`，逐个 `override` 14 个 RPC 方法。 | 类设计 |
| H-CLS-20 | 通过接口注入依赖，测试用替身实现 | `src/core/core.cppm:62`；`tests/core/fake_wal.h:27`；`src/storage/storage.cppm:55` | `Engine::OpenWith(std::unique_ptr<Wal> wal)` 接收任意 `Wal` 实现；`FakeWal final : public Wal` 在内存里模拟并可注入错误；`FileWalOptions::write_override` 让测试替换真实写盘。 | 类设计 |
| H-CLS-21 | 访问控制与项目命名约定 | `src/core/api.cppm:80`；`src/storage/file_wal_impl.cpp:423`；`src/storage/storage.cppm:48` | 成员变量以下划线结尾（`wal_`）；常量以 `k` 开头；简单读取函数用小写（`last_lsn()`）；名字以 `Locked` 结尾的函数要求调用者已持锁（`WriteLocked`）。 | 类设计 |

## 3. 指针、内存与生命周期（H-MEM）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-MEM-01 | `unique_ptr` 的所有权转移 | `src/core/engine_impl.cpp:98`；`src/core/engine_impl.cpp:101` | `return Start(std::move(wal), -1);`；`std::unique_ptr<Engine> engine(new Engine(std::move(wal), lock_fd));`。WAL 的所有权从调用者一路移进引擎。 | 内存 |
| H-MEM-02 | `make_unique` 创建派生类并隐式转成基类指针 | `src/storage/file_wal_impl.cpp:586`–`587`；`src/index/index_factory_impl.cpp:15`–`17` | 函数返回类型是 `StatusOr<std::unique_ptr<Wal>>`，函数体里创建的是 `std::make_unique<FileWal>(dir, options)`。 | 内存 |
| H-MEM-03 | 私有构造函数不能用 `make_unique`，改用 `new` | `src/core/engine_impl.cpp:101` | `make_unique` 在类外调用构造函数，访问不到私有构造，所以这里显式写 `new Engine(...)` 并立刻交给 `unique_ptr`。 | 内存 |
| H-MEM-04 | `unique_ptr` 带函数指针删除器 | `src/storage/file_wal_impl.cpp:265`；`src/storage/file_wal_impl.cpp:268` | `using FileHandle = std::unique_ptr<std::FILE, decltype(&std::fclose)>;`；`FileHandle file(std::fopen(path.c_str(), "wb"), &std::fclose);` | 内存 |
| H-MEM-05 | `unique_ptr` 带 lambda 删除器管理 mmap 映射 | `src/storage/file_wal_impl.cpp:306`–`307` | `const auto unmap = [size](void *data) { ::munmap(data, size); };` 与 `const std::unique_ptr<void, decltype(unmap)> mapping(ptr, unmap);` | 内存 |
| H-MEM-06 | `unique_ptr<T[]>` 数组形式与两级结构 | `src/core/columns.cppm:45`；`src/core/column_store_impl.cpp:75`、`90` | 外层是块目录 `unique_ptr<unique_ptr<float[]>[]>`，内层每块是 `std::make_unique<float[]>(kChunkRows * dim_)`。 | 内存 |
| H-MEM-07 | `release()` 与 `reset()` | `src/common/concurrent_bitmap_impl.cpp:149`；`src/core/engine_impl.cpp:59`；`src/server/main.cpp:96`–`97` | `chunks_[index].store(chunk.release(), ...)` 把所有权交给原子裸指针；`wal_.reset();` 提前销毁对象。 | 内存 |
| H-MEM-08 | 手写 `new` 与 `delete` | `src/common/concurrent_bitmap_impl.cpp:46`；`src/common/concurrent_bitmap_impl.cpp:33` | `chunk = new Chunk();` 之后存进 `std::atomic<Chunk *>`，析构函数里逐个 `delete`。这是全仓库唯一成对手写的地方，原因是原子指针不能直接存 `unique_ptr`。 | 内存 |
| H-MEM-09 | `shared_ptr` 作成员并整体替换 | `src/core/table.cppm:44`；`src/core/snapshot_impl.cpp:116`；`src/core/table_impl.cpp:570` | `std::shared_ptr<VectorIndex> dense_index;`。查询在读锁内复制一份 `shared_ptr` 后放锁；重建时 `slot->dense_index.swap(fresh);`。旧图在最后一个查询结束时自动销毁。 | 内存 |
| H-MEM-10 | `shared_ptr<Table>` 转成 `shared_ptr<const Table>` | `src/core/core.cppm:85`；`src/core/engine_impl.cpp:351` | 对外只发放只读视图，调用者拿着它时即使表被删除也不会悬垂。 | 内存 |
| H-MEM-11 | 不拥有对象的裸指针 | `src/common/common.cppm:33`–`34`；`src/index/api.cppm:58` | `const ConcurrentBitmap *tombstones_;`、`const Bitmap *allow_;`；索引只保存 `const DenseVectorAccessor *accessor`，向量数据归列存所有。空指针表示“没有这项限制”。 | 内存 |
| H-MEM-12 | 视图类型不拥有数据，存在悬垂风险 | `src/common/types.cppm:42`；`src/storage/byte_io.cppm:27`；`src/core/table_impl.cpp:374` | `std::span<const uint32_t> indices;`；`StringByteReader` 只保存 `string_view`；`absl::flat_hash_set<std::string_view> batch_keys;` 里的视图指向 `rows` 里的字符串，`rows` 必须活得更久。 | 内存 |
| H-MEM-13 | 按值接收再 `std::move`（接收所有权的参数写法） | `src/core/engine_impl.cpp:358`、`361`；`src/core/schema_impl.cpp:163` | `Insert(..., std::vector<RowInput> rows)` 再 `DoWriteRows(..., std::move(rows), ...)`；构造函数 `table_name_(std::move(table_name))`。 | 内存 |
| H-MEM-14 | 右值引用参数 | `src/core/table_impl.cpp:191` | `ScalarValue ToScalar(Value &&value)` 明确要求调用者交出这个值。 | 内存 |
| H-MEM-15 | 对临时量与将亡值取内容 | `src/common/status.h:28`–`30` | `return std::move(statusor).status();` 与 `lhs = *std::move(statusor)`，把值从 `StatusOr` 里移出而不是拷贝。 | 内存 |
| H-MEM-16 | 分块存储保证已发布数据的地址不变 | `src/core/column_store_impl.cpp:29`、`83`；`tests/core/column_store_test.cpp:25` | 每块 1024 行，追加时只新建块，从不搬动旧块。读者拿到的 `span` 在并发追加期间仍然有效。测试名是 `DenseChunksKeepAddressesStable`。 | 内存 |
| H-MEM-17 | `thread_local` 对象 | `src/index/hnsw/hnsw_impl.cpp:293` | `thread_local VisitedList visited;` 每个查询线程各有一份访问标记数组，跨查询复用，线程退出时销毁。 | 内存 |
| H-MEM-18 | 对象销毁顺序由代码显式安排 | `src/server/main.cpp:93`–`97` | `server->Wait();`、`signal_thread.join();`、`running->server.reset();`、`engine->reset();`。服务端先于引擎销毁，因为服务里有对引擎的引用。 | 内存 |
| H-MEM-19 | 文件描述符的手动管理 | `src/core/engine_impl.cpp:77`–`92`、`61`–`62` | `::open(...)` 得到 `fd`，每条失败路径都要 `::close(fd)`，成功后交给 `Engine` 在析构时关闭。这里没有包装类，全靠手写配对。 | 内存 |
| H-MEM-20 | `std::FILE *` 的手动关闭 | `src/storage/file_wal_impl.cpp:333`、`413`、`440` | `FileWal` 的 `file_` 是裸 `FILE *`，在析构与轮换时 `fclose`。 | 内存 |
| H-MEM-21 | 由 `optional` 得到可空指针 | `src/core/table_impl.cpp:566` | `allow.has_value() ? &*allow : nullptr`。 | 内存 |
| H-MEM-22 | 容器预留与“先交换出去再处理” | `src/index/top_k.cppm:22`；`src/common/concurrent_bitmap_impl.cpp:117`–`151` | `heap_.reserve(std::min<size_t>(k, candidates));`；`ConcurrentBitmap::Load` 先把全部数据解析到临时 `parsed`，确认无误后再一次性安装，失败时对象保持原样。 | 内存 |

## 4. 标准库（H-STL）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-STL-01 | `std::vector` 的常用操作 | `src/core/table_impl.cpp:324`；`src/index/top_k.cppm:22`；`src/core/snapshot_impl.cpp:111`；`src/storage/file_wal_impl.cpp:573` | 排序后 `erase(std::unique(...), end())` 去重；`reserve`；`emplace_back`；`segments_.erase(segments_.begin(), segments_.end() - 1);` 删除一段。 | 标准库 |
| H-STL-02 | `std::vector<bool>` 与 `std::vector<int8_t>` | `src/index/hnsw/hnsw_impl.cpp:379`；`src/index/hnsw/hnsw.cppm:80` | 可达性统计用 `std::vector<bool> seen`；层号用 `std::vector<int8_t> level_` 省内存。 | 标准库 |
| H-STL-03 | `std::string` 与 `std::string_view` | `src/storage/file_wal_impl.cpp:126`、`315`；`src/server/hector_service.cpp`（`StartServer`） | `starts_with`、`substr`、`rfind(':')`、`std::string::npos`；参数一律用 `std::string_view` 传只读字符串。 | 标准库 |
| H-STL-04 | `std::span`（C++20） | `src/common/types.cppm:42`；`src/index/inverted_impl.cpp:127`、`140`；`bench/hector_eval.cpp:216` | `subspan(1)`、`front()`、`first(k)`、用一对迭代器赋值 `cursor.rest = {next, rows.end()};`。全项目用 `span` 表示“一段连续内存的只读或可写视图”。 | 标准库 |
| H-STL-05 | `std::byte` 与字节视图转换 | `src/common/byte_stream_impl.cpp:25`、`63`、`93` | `std::array<std::byte, sizeof(T)> bytes;`；`std::as_bytes(std::span(...))`；`std::as_writable_bytes(...)`。 | 标准库 |
| H-STL-06 | `std::array` | `src/common/bitmap.cppm:76`；`bench/distance_kernel_bench.cpp:25` | `using Chunk = std::array<std::atomic<uint64_t>, kWordsPerChunk>;`；嵌套 `std::array` 作函数指针表。 | 标准库 |
| H-STL-07 | `std::map` 加透明比较器做异构查找 | `src/core/core.cppm:145`；`src/core/engine_impl.cpp:189`、`200` | `std::map<std::string, Database, std::less<>> databases_;` 允许直接用 `string_view` 查找而不构造 `std::string`。`lower_bound` 得到的位置再传给 `emplace_hint`。 | 标准库 |
| H-STL-08 | `std::unordered_map` | `src/index/inverted.cppm:42`；`src/index/inverted_impl.cpp:26`、`61` | `std::unordered_map<uint32_t, PostingList> lists_;`；`operator[]` 不存在则创建。 | 标准库 |
| H-STL-09 | `std::optional` | `src/common/common.cppm:27`；`src/common/row_filter_impl.cpp:30`；`src/index/hnsw/hnsw_impl.cpp:284` | 返回 `std::optional<size_t>`；`return std::nullopt;`；`if (const auto visible = filter.VisibleBelow(ef))` 直接用作条件。 | 标准库 |
| H-STL-10 | `std::variant` 及其访问方式 | `src/core/api.cppm:22`、`153`；`src/core/column_store_impl.cpp:221`；`src/core/table_impl.cpp:129`、`202`；`src/core/filter_impl.cpp:37`、`77` | `using Value = std::variant<int64_t, float, std::string, std::vector<float>, SparseVector>;`。访问方式有 `std::get_if`、`std::holds_alternative`、`std::get<T>`、`std::visit`、`index()`、`std::variant_npos`、`std::monostate`。 | 标准库 |
| H-STL-11 | `std::function` 作回调类型 | `src/storage/storage.cppm:28`、`44`、`55` | `using WalVisitor = std::function<absl::Status(const WalRecord &)>;`；快照的保存与加载逻辑也通过 `std::function` 传给存储层。 | 标准库 |
| H-STL-12 | `std::pair` 与插入结果 | `src/core/table_impl.cpp:381`、`448` | `if (!batch_keys.insert(pk).second)` 用 `.second` 判断是否真的插入了新元素；`it->second` 取映射值。 | 标准库 |
| H-STL-13 | 排序类算法 | `src/storage/file_wal_impl.cpp:101`；`src/index/hnsw/int8.cppm:57`；`src/core/fusion_impl.cpp:44` | `std::sort` 加 lambda 比较器；`std::partial_sort` 只排出前若干名。 | 标准库 |
| H-STL-14 | 堆算法 | `src/index/top_k.cppm:29`–`39` | `std::push_heap`、`std::pop_heap`、`std::sort_heap`，直接在 `vector` 上维护最大堆。 | 标准库 |
| H-STL-15 | `std::priority_queue` 带自定义比较器 | `src/index/hnsw/hnsw_impl.cpp:98`–`99` | `std::priority_queue<Hit, std::vector<Hit>, decltype(farther)> candidates;` | 标准库 |
| H-STL-16 | 查找与判定类算法 | `src/index/inverted_impl.cpp:34`；`src/core/table_impl.cpp:47`、`55`；`src/index/hnsw/hnsw_impl.cpp:133` | `std::lower_bound` 加自定义比较做二分；`std::all_of`；`std::adjacent_find` 判断严格递增。 | 标准库 |
| H-STL-17 | 生成与批量修改类算法 | `src/core/table_impl.cpp:64`；`src/storage/file_wal_impl.cpp:387`；`src/core/column_store_impl.cpp:93` | `std::iota` 生成下标后做间接排序；`std::erase_if`（C++20）；`std::copy`。测试里还有 `std::generate`、`std::shuffle`、`std::copy_n`、`std::accumulate`。 | 标准库 |
| H-STL-18 | `std::min`、`std::max` 显式指定模板实参 | `src/index/top_k.cppm:22`；`src/index/hnsw/hnsw_impl.cpp:43` | `std::min<size_t>(k, candidates)`，两个实参类型不同时必须这样写。 | 标准库 |
| H-STL-19 | `std::exchange` | `src/index/hnsw/hnsw_impl.cpp:57` | `return std::exchange(marks[id], epoch) != epoch;` 一步完成“写入新值并拿到旧值”。 | 标准库 |
| H-STL-20 | `<bit>` 头（C++20） | `src/common/bitmap_impl.cpp:69`、`85`；`src/common/byte_stream_impl.cpp:54`、`79` | `std::popcount`、`std::countr_zero`、`std::bit_cast<uint32_t>(value)`。 | 标准库 |
| H-STL-21 | `std::numeric_limits` | `src/index/top_k.cppm:17`；`src/common/byte_stream_impl.cpp:57`；`src/index/inverted_impl.cpp:103` | `infinity()`、`max()`、`epsilon()`、测试里的 `quiet_NaN()`。 | 标准库 |
| H-STL-22 | `<cmath>` 函数 | `src/index/top_k.cppm:17`；`src/core/table_impl.cpp:47`；`src/distance/metric_impl.cpp:82`、`107`；`src/index/hnsw/hnsw_impl.cpp:44` | `std::isnan`、`std::isfinite`、`std::round`、`std::sqrt`、`std::log`。 | 标准库 |
| H-STL-23 | `std::filesystem` 与不抛异常的重载 | `src/storage/file_wal_impl.cpp:83`–`84`、`377`、`398`；`src/core/engine_impl.cpp:76` | `fs::directory_iterator it(dir, ec);`、`fs::create_directories(dir_, ec)`、`fs::resize_file(...)`、路径拼接 `dir / kLockFileName`。每次都传 `std::error_code` 以避免抛异常。 | 标准库 |
| H-STL-24 | C++ 文件流 | `src/storage/file_wal_impl.cpp:110`；`bench/eval_io_impl.cpp:20`–`27`；`bench/hector_eval.cpp:368`–`369` | `std::string data{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};` 一次读完整个文件；`std::ios::binary \| std::ios::ate`、`tellg`、`seekg`、`read`；`csv.exceptions(...)`。 | 标准库 |
| H-STL-25 | C 标准输入输出 | `src/storage/file_wal_impl.cpp:239`、`251`、`413`、`440`、`568`；`src/server/main.cpp`（`main` 的 `catch` 分支） | `std::fopen` 的 `"wb"`、`"ab"`、`"wbx"` 模式；`std::fwrite`；`std::fflush`；`std::fclose`；`std::rename`；`std::fprintf(stderr, ...)`。WAL 选用 C 接口是因为需要拿到文件描述符做 `fcntl`。 | 标准库 |
| H-STL-26 | `<chrono>` | `src/server/main.cpp:47`、`91`；`bench/hector_eval.cpp:33`、`283` | `std::chrono::seconds(3)`；`system_clock::now() + kShutdownGrace`；`steady_clock`；`std::chrono::duration<double, std::micro>`。 | 标准库 |
| H-STL-27 | 随机数库 | `tests/common/concurrent_bitmap_test.cpp:94`–`95`；`bench/hector_eval.cpp:105` | `std::mt19937`、`std::uniform_int_distribution`、`std::normal_distribution`。 | 标准库 |
| H-STL-28 | `std::from_chars` 与 `std::errc` | `bench/hector_eval.cpp:50`–`51` | 不抛异常、不依赖区域设置的数字解析。 | 标准库 |
| H-STL-29 | 字符串流与格式控制 | `bench/hector_eval.cpp:240`、`438`–`439` | `std::istringstream` 配合 `std::getline(widths, width, ',')` 按逗号切分；`std::setprecision(12)`。 | 标准库 |
| H-STL-30 | `std::memcpy` | `src/storage/byte_io_impl.cpp:27` | `std::memcpy(out.data(), data_.data() + pos_, out.size());` | 标准库 |

## 5. 模板与现代 C++ 特性（H-TPL）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-TPL-01 | 函数模板与 `sizeof(T)` | `src/common/byte_stream_impl.cpp:24`–`32` | `template <typename T> absl::Status WriteLittleEndian(ByteWriter &writer, T value)`；`ReadLittleEndian<T>` 调用时显式给出 `T`。 | 模板 |
| H-TPL-02 | 以类模板为返回类型的函数模板 | `src/core/column_store_impl.cpp:36`；`bench/hector_eval.cpp:42` | `template <typename T> absl::StatusOr<T> OrDataLoss(std::string_view column, absl::StatusOr<T> value)` 把任意错误统一改写成 `DataLoss`。 | 模板 |
| H-TPL-03 | 成员函数模板，模板参数是可调用对象 | `src/index/hnsw/hnsw.cppm:64`–`65`；`src/index/hnsw/hnsw_impl.cpp:94` | `template <class ScoreFn> std::vector<Hit> SearchLayer(const ScoreFn &score, ...) const;` 同一套搜索代码既能用浮点打分，也能用 int8 打分，并且能被内联。定义在实现文件里是可行的，因为所有调用都在同一个文件。 | 模板 |
| H-TPL-04 | 别名模板与成员函数指针类型 | `tests/build/proto_smoke_test.cpp:19` | `template <typename Request, typename Response> using UnaryHandler = ::grpc::Status (Service::*)(::grpc::ServerContext *, const Request *, Response *);` | 模板 |
| H-TPL-05 | `static_assert` 与类型特征 | `tests/build/proto_smoke_test.cpp:22`；`tests/common/types_test.cpp:12`–`14` | `static_assert(std::is_same_v<decltype(&Service::Insert), UnaryHandler<...>>);`；`static_assert(std::is_abstract_v<DenseVectorAccessor>);`。编译期就能发现接口签名变化。 | 模板 |
| H-TPL-06 | lambda 的各种捕获方式 | `src/common/bitmap_impl.cpp:75`；`src/core/engine_impl.cpp:108`；`src/storage/file_wal_impl.cpp:520`、`387`、`306` | `[&]` 全部按引用；`[this]`；混合 `[after, upto, &visit]`；按值 `[snapshot_lsn]`、`[size]`。 | 现代特性 |
| H-TPL-07 | 初始化捕获（把对象移进闭包） | `src/index/hnsw/int8.cppm:36` | `return [this, code = std::move(code), params](RowId id) { ... };` 闭包自己持有量化后的查询向量。 | 现代特性 |
| H-TPL-08 | 泛型 lambda | `src/index/flat_index_impl.cpp:40`；`src/core/table_impl.cpp:202` | `const auto scan = [&](uint32_t limit, const auto &score) {`；`[](const auto &v) { return Value{v}; }`。 | 现代特性 |
| H-TPL-09 | 立即调用的 lambda 与显式返回类型 | `src/server/hector_service.cpp:92`–`100`、`143`–`151` | `const absl::Status status = [&]() -> absl::Status { ... }();`。这样 lambda 内部可以用“出错就 return”的宏，外层再统一转换成 gRPC 状态。 | 现代特性 |
| H-TPL-10 | 返回类型为 `auto` 的函数返回闭包 | `src/index/hnsw/int8.cppm:33` | `auto Scorer(std::span<const float> query) const {`，闭包类型没有名字，只能靠 `auto` 推导。 | 现代特性 |
| H-TPL-11 | `decltype` 的四种用法 | `src/storage/file_wal_impl.cpp:265`；`src/index/hnsw/int8.cppm:45`；`src/core/table_impl.cpp:217`；`src/index/inverted_impl.cpp:48` | 取函数指针类型 `decltype(&std::fclose)`；取成员类型 `decltype(SearchRoute::query) query;`；取容器元素类型 `sizeof(decltype(lists_)::value_type)`；取 lambda 类型 `decltype(farther)`。 | 现代特性 |
| H-TPL-12 | `std::visit` 配合 `std::decay_t<decltype(c)>` | `src/core/filter_impl.cpp:74`–`77` | 泛型 lambda 里用 `using T = std::decay_t<decltype(c)>;` 得到当前分支的类型，再 `std::get<T>(value)` 取另一个 `variant` 的同类型值。 | 模板 |
| H-TPL-13 | 类模板实参推导 | `src/storage/file_wal_impl.cpp:553`；`src/common/byte_stream_impl.cpp:63`；`bench/distance_kernel_bench.cpp:25`；`src/index/hnsw/hnsw_impl.cpp:232` | `std::lock_guard lock(mu_);`、`std::span(value.data(), value.size())`、`std::array{...}`、`std::unique_lock(locks->entry)` 都没写尖括号。同一仓库里也有写全的 `std::lock_guard<std::mutex>`（`file_wal_impl.cpp:457`）。 | 现代特性 |
| H-TPL-14 | `auto`、`const auto *`、`auto &` | `src/core/column_store_impl.cpp:221`；`src/index/inverted_impl.cpp:26`、`34` | `if (const auto *s = std::get_if<std::string>(&v))`；`auto &list = lists_[...]`；`auto pos = std::lower_bound(...)`。 | 现代特性 |
| H-TPL-15 | 移动语义的整体图景 | `src/core/engine_impl.cpp:200`、`268`；`src/core/column_store_impl.cpp:157` | `emplace_hint(position, std::move(key), std::move(created))`；`chunk[n % kChunkRows] = std::move(v);`。项目里凡是 `vector`、`string`、`unique_ptr` 易主的地方都显式写 `std::move`。 | 现代特性 |
| H-TPL-16 | `std::bit_cast`（C++20）代替指针强转 | `src/common/byte_stream_impl.cpp:54`；`src/core/column_store_impl.cpp:245`；`tests/core/wal_codec_test.cpp:75` | `std::bit_cast<uint32_t>(value)` 把 `float` 的位模式当整数取出；`int64_t` 与 `uint64_t` 互转也用它。 | 现代特性 |

## 6. C++20 模块（H-MOD）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-MOD-01 | 模块接口单元的固定结构 | `src/common/common.cppm:1`–`8` | 第 1 行 `module;` 开启全局模块片段，随后放传统 `#include`，再写 `export module hector.common;`。 | 模块 |
| H-MOD-02 | 模块分区与 `export import` | `src/index/index.cppm:10`–`15`；`src/index/api.cppm:10` | `export module hector.index;` 里 `export import :api;`、`export import :hnsw;`、`export import :inverted;`；分区文件写 `export module hector.index:api;`。 | 模块 |
| H-MOD-03 | 不对外导出的内部分区 | `src/index/flat_index_impl.cpp:15`–`16`；`src/index/CMakeLists.txt:8` | 实现文件 `import :top_k; import :int8;`。CMake 把这两个文件放进私有文件集 `PRIVATE FILE_SET index_private TYPE CXX_MODULES`，模块外看不到。 | 模块 |
| H-MOD-04 | 模块实现单元 | `src/distance/metric_autovec_impl.cpp:1`–`5`；`src/common/types_impl.cpp` | 实现文件写 `module hector.distance;`（没有 `export`），自动看到本模块接口里的声明。项目约定是 `x.cppm` 配 `x_impl.cpp`。 | 模块 |
| H-MOD-05 | `export namespace` 与选择性导出 | `src/distance/distance.cppm:10`；`src/index/index.cppm:18` | `export namespace hector { ... }` 里的名字全部导出；写在普通 `namespace hector` 里的 `class Int8Codes;` 则不导出。 | 模块 |
| H-MOD-06 | 模块之间的 `import` | `src/core/core.cppm:23`–`24`；`src/index/index.cppm:14`–`15` | `import hector.common;`、`import hector.storage;`。 | 模块 |
| H-MOD-07 | 普通头文件里 `import` 模块 | `src/server/hector_service.h:15` | 服务层因为要包含 gRPC 生成的头文件，仍用 `.h` 加头文件保护，但通过 `import hector.core;` 使用引擎。 | 模块 |
| H-MOD-08 | 宏不能随模块导出 | `src/common/status.h:1`–`36` | 错误处理宏只能留在头文件里，每个要用宏的文件都在全局模块片段里 `#include "status.h"`。这解释了为什么模块化之后仍然存在一个头文件。 | 模块 |
| H-MOD-09 | 把测试写成模块实现单元以访问非导出实体 | `tests/core/column_store_test.cpp:1`、`13`–`15` | 测试文件开头是 `module;`，随后 `module hector.core;`，因此能直接测试模块内部未导出的函数。 | 模块 |
| H-MOD-10 | 模块对构建系统的要求 | `CMakeLists.txt:1`；`CMakePresets.json:12`、`15`；`tests/build/CMakeLists.txt:4`–`9` | 需要 CMake 3.28 以上、Ninja 生成器、Homebrew LLVM 的 `clang++`。`ConfigureTest.DistanceBuildGraph` 检查距离测试的构建命令里不出现上层模块。 | 模块 |

## 7. 预处理与宏（H-MAC）

### 7.1 全部自定义宏

仓库里手写的函数式宏只有 5 个，全部在 `src/common/status.h`。另有 6 个头文件保护宏和 3 个通过 CMake 注入的编译定义。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-MAC-01 | `HECTOR_RETURN_IF_ERROR(expr)` | `src/common/status.h:11`–`16` | 表达式结果不是 OK 就让当前函数直接返回这个状态。展开见下方。 | 宏 |
| H-MAC-02 | `HECTOR_ASSIGN_OR_RETURN(lhs, expr)` | `src/common/status.h:21` | 表达式是 `StatusOr<T>`，成功则把值移动赋给 `lhs`，失败则返回其状态。它只是转发到下一个宏。 | 宏 |
| H-MAC-03 | `HECTOR_ASSIGN_OR_RETURN_IMPL_(statusor, lhs, expr)` | `src/common/status.h:25`–`30` | 真正的三条语句。第一个参数是自动生成的临时变量名。 | 宏 |
| H-MAC-04 | `HECTOR_STATUS_CONCAT_INNER_(a, b)` | `src/common/status.h:33` | `a##b`，用记号粘贴运算符把两个记号拼成一个标识符。 | 宏 |
| H-MAC-05 | `HECTOR_STATUS_CONCAT_(a, b)` | `src/common/status.h:34` | 多包一层，让 `__LINE__` 先被替换成行号再粘贴。少了这一层会得到字面的 `hector_statusor___LINE__`。 | 宏 |
| H-MAC-06 | 头文件保护宏 | `src/common/status.h:1`–`2`；`src/server/hector_service.h:1`；`src/server/proto_convert.h:1`；`src/server/status_convert.h:1`；`tests/core/fake_wal.h:1`；`tests/index/fake_accessors.h:1` | `#ifndef HECTOR_COMMON_STATUS_H_`、`#define ...`、文件末尾 `#endif`。命名规则是路径大写加下划线结尾。 | 宏 |
| H-MAC-07 | 编译定义 `HECTORD_PATH` | `tests/server/CMakeLists.txt:9`–`10`；`tests/server/hectord_cli_test.cpp:36` | CMake 把 `hectord` 可执行文件的绝对路径作为字符串字面量注入，代码里写 `constexpr const char *kHectordPath = HECTORD_PATH;`。 | 宏 |
| H-MAC-08 | 编译定义 `NDEBUG_SANITIZER` 与 `PROTOBUF_MESSAGE_GLOBALS_TEMPORARY_OPTOUT` | `cmake/HectorSanitizers.cmake:28`；`proto/CMakeLists.txt:35` | 只在开启地址消毒器时定义，用来让本项目与 Homebrew 预编译的 abseil、protobuf 在内部布局上保持一致。 | 宏 |

**展开示例一。** 源码写法：

```cpp
HECTOR_RETURN_IF_ERROR(record.WriteU64(lsn));
```

预处理后等价于：

```cpp
do {
    if (::absl::Status hector_status_ = (record.WriteU64(lsn)); !hector_status_.ok()) {
        return hector_status_;
    }
} while (false);
```

`do { ... } while (false)` 的作用是让宏在语法上表现为一条语句，后面可以正常跟分号，也可以安全地放进不带花括号的 `if` 分支。

**展开示例二。** 假设下面这行位于源文件第 162 行（`src/core/engine_impl.cpp:162` 的真实代码）：

```cpp
HECTOR_ASSIGN_OR_RETURN(const Lsn lsn, wal_->Append(type, payload));
```

预处理后等价于：

```cpp
auto hector_statusor_162 = (wal_->Append(type, payload));
if (!hector_statusor_162.ok()) {
    return std::move(hector_statusor_162).status();
}
const Lsn lsn = *std::move(hector_statusor_162);
```

这个宏展开成三条语句并且会声明新变量，所以头文件注释明确写着它不能用在不带花括号的 `if` 或 `else` 分支里。变量名带行号是为了让同一个函数里多次使用时不重名。

### 7.2 其他预处理知识

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-MAC-09 | `#include` 的两种括号与 `SYSTEM` 包含目录 | `src/core/api.cppm:3`；`src/server/hector_service.h:4`；`proto/CMakeLists.txt:27` | `#include "absl/container/flat_hash_map.h"` 与 `#include <grpcpp/grpcpp.h>`。生成代码目录以 `SYSTEM` 方式加入，其中的警告不会让本项目的 `-Werror` 失败。 | 宏 |
| H-MAC-10 | 条件编译 | `src/server/main.cpp:36`–`41` | `#ifdef ABSL_HAVE_ADDRESS_SANITIZER` 之内才定义 `__asan_default_options`。 | 宏 |
| H-MAC-11 | `#pragma` 改变局部浮点语义 | `src/distance/metric_autovec_impl.cpp:10`、`20` | `#pragma clang fp reassociate(on)` 只在这个函数里允许编译器改变浮点加法顺序，从而生成向量化代码。 | 宏 |
| H-MAC-12 | 静态检查的抑制注释 | `src/common/status.h:24`、`31`；`src/core/engine_impl.cpp:51`；`tests/server/hectord_cli_test.cpp:24` | `// NOLINTBEGIN(bugprone-macro-parentheses)` 与 `// NOLINTEND(...)`；`// NOLINTNEXTLINE(bugprone-exception-escape)`；行尾 `// NOLINT(...)`。每处都带具体检查名。 | 宏 |
| H-MAC-13 | 预定义宏 `__LINE__` | `src/common/status.h:21` | 用来生成不重复的局部变量名。 | 宏 |
| H-MAC-14 | 第三方宏：命令行参数 | `src/server/main.cpp:30`–`31`、`50` | `ABSL_FLAG(std::string, data_dir, "./hector_data", "...");` 会定义全局变量 `FLAGS_data_dir`，读取时写 `absl::GetFlag(FLAGS_data_dir)`。 | 宏 |
| H-MAC-15 | 第三方宏：测试框架 | `tests/core/engine_test.cpp:95`；`tests/core/schema_test.cpp:118`、`150`；`tests/distance/distance_kernel_test.cpp:69` | `TEST`（87 处）、`TEST_F`（70 处）、`TEST_P`（1 处）、`INSTANTIATE_TEST_SUITE_P`、`EXPECT_*` 与 `ASSERT_*` 系列、`SCOPED_TRACE`、`ADD_FAILURE`、`ASSERT_EXIT`。 | 宏 |
| H-MAC-16 | 第三方宏：基准注册 | `bench/distance_kernel_bench.cpp:39` | `BENCHMARK(BM_DistanceKernel)->ArgsProduct({...})->ArgNames({...});` | 宏 |
| H-MAC-17 | 系统头里的宏常量 | `src/storage/file_wal_impl.cpp:229`、`239`、`302`–`303`；`src/core/engine_impl.cpp:77`、`81`；`src/server/hector_service.cpp`（`StartServer`） | `O_RDONLY`、`O_DIRECTORY`、`O_CREAT`、`O_CLOEXEC`、`F_FULLFSYNC`、`PROT_READ`、`MAP_PRIVATE`、`MAP_FAILED`、`LOCK_EX`、`LOCK_NB`、`EWOULDBLOCK`、`errno`、`GRPC_ARG_ALLOW_REUSEPORT`、`UINT32_MAX`、`SIZE_MAX`、`FLT_EPSILON`、`WIFEXITED`。 | 宏 |

## 8. 错误处理（H-ERR）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-ERR-01 | 全项目用返回值表示错误，库代码不抛异常 | `src/storage/storage.cppm:36`–`46`；`src/common/byte_stream.cppm:40`–`46` | 只会失败不产生值的函数返回 `absl::Status`，会产生值的返回 `absl::StatusOr<T>`。在 `src` 里 `absl::Status` 出现 169 次，`absl::StatusOr` 出现 129 次。 | 错误处理 |
| H-ERR-02 | `StatusOr<T>` 的取值方式 | `src/server/hector_service.cpp:84`–`85`；`src/core/engine_impl.cpp:163` | `.ok()` 判断、`*x` 取值、`x->` 访问成员、`.status()` 取错误。 | 错误处理 |
| H-ERR-03 | 错误码的分工 | `src/core/table_impl.cpp:550`；`src/storage/file_wal_impl.cpp:203`；`src/core/column_store_impl.cpp:45`；`src/server/hector_service.cpp`（`StartServer`） | 输入不合法用 `InvalidArgumentError`（23 处）；磁盘数据损坏用 `DataLossError`（24 处）；状态不允许用 `FailedPreconditionError`；另有 `NotFoundError`、`AlreadyExistsError`、`InternalError`、`UnavailableError`、`ResourceExhaustedError`、`OutOfRangeError`。 | 错误处理 |
| H-ERR-04 | 用 `absl::StrCat` 拼出带路径的错误信息 | `src/server/proto_convert.cpp:22`；`src/core/table_impl.cpp:42` | `FieldError(path, detail)` 生成形如 `rows[0].fields["emb"]: value is empty` 的信息，测试在 `service_integration_test.cpp:339` 逐字断言。 | 错误处理 |
| H-ERR-05 | 把 `errno` 转成状态 | `src/storage/file_wal_impl.cpp:220`–`225`、`233` | `absl::ErrnoToStatus(error, message)`；并且在调用其他函数之前先把 `errno` 存进局部变量，避免被覆盖。 | 错误处理 |
| H-ERR-06 | C 接口靠返回值报告错误，每次都要检查 | `src/storage/file_wal_impl.cpp:239`、`251`、`303`、`568`；`src/core/engine_impl.cpp:81` | `fwrite` 返回写入的元素数，`mmap` 失败返回 `MAP_FAILED`，`rename` 与 `flock` 失败返回非零。 | 错误处理 |
| H-ERR-07 | 用 `std::error_code` 重载避免文件系统函数抛异常 | `src/storage/file_wal_impl.cpp:83`–`84`、`376`–`377` | `std::error_code ec; fs::create_directories(dir_, ec);` | 错误处理 |
| H-ERR-08 | 失败态：持久化出错后拒绝后续写入 | `src/core/engine_impl.cpp:153`、`163`–`165`；`src/core/core.cppm:138`；`tests/core/engine_test.cpp:292` | 日志同步失败后设置 `failed_ = true`，之后所有写操作返回 `engine is in failed state`。此时内存与磁盘是否一致已无法判断，所以不再接受写入。`FileWal` 内部也有同样的失败态。 | 错误处理 |
| H-ERR-09 | 先校验、再写日志、最后改内存 | `src/core/engine_impl.cpp:262`–`278`；`tests/core/engine_test.cpp:234`、`269` | 校验失败时什么都不写入日志（测试 `FailedValidationAppendsNothing`）；日志失败时内存不变（测试 `WalFailureLeavesMemoryUnchanged`）。 | 错误处理 |
| H-ERR-10 | 对磁盘数据不信任：防御式解码 | `src/core/wal_codec_impl.cpp:49`、`57`；`src/storage/file_wal_impl.cpp:122`–`183` | `ReadCount` 在分配内存前先核对剩余字节够不够，防止损坏的计数导致巨量分配；`Finish` 拒绝多余字节；段解析检查魔数、版本、两个 CRC 与 LSN 连续性。 | 错误处理 |
| H-ERR-11 | 内部状态到 gRPC 状态的转换 | `src/server/status_convert.cpp:7`–`14`；`src/server/hector_service.cpp:24`–`26` | absl 与 gRPC 的状态码数值一致，所以用 `static_cast<grpc::StatusCode>(raw)` 直接转换，并先检查取值范围。失败时用 `spdlog::warn` 记一行日志。 | 错误处理 |
| H-ERR-12 | 异常只在程序入口处接住 | `src/server/main.cpp:108`–`117` | `try { ... } catch (const std::exception &e) { ... } catch (...) { ... }`。注释说明 spdlog 与 `std::thread` 失败时会抛异常，所以在 `main` 里统一转成退出码 1。 | 错误处理 |
| H-ERR-13 | 命令行工具里的异常风格 | `bench/hector_eval.cpp:38`、`52`、`466` | 评测工具直接 `throw std::runtime_error(...)`、`throw std::invalid_argument(...)`，在 `main` 里 `catch`。同一个仓库里库代码与工具代码采用了不同的错误策略。 | 错误处理 |
| H-ERR-14 | 析构函数不能让错误逃出 | `src/core/engine_impl.cpp:51`–`57` | 析构里同步日志失败只能记日志，不能返回也不能抛。那行 `NOLINTNEXTLINE(bugprone-exception-escape)` 就是为此而加。 | 错误处理 |
| H-ERR-15 | 把 NaN 规整成正无穷以保证排序合法 | `src/index/top_k.cppm:15`–`17` | `return std::isnan(d) ? std::numeric_limits<float>::infinity() : d;`。NaN 与任何数比较都为假，会破坏堆与排序要求的严格弱序。 | 错误处理 |

## 9. 并发（H-CON）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-CON-01 | 互斥锁与 `lock_guard` | `src/storage/file_wal_impl.cpp:365`、`457`；`src/core/engine_impl.cpp:359` | `std::mutex mu_;`、`std::lock_guard<std::mutex> lock(mu_);`。作用域结束自动解锁。 | 并发 |
| H-CON-02 | 读写锁 | `src/index/index.cppm:48`；`src/index/flat_index_impl.cpp:31`、`39`；`src/core/engine_impl.cpp:173`、`199` | `std::shared_mutex`；写者用 `std::unique_lock lock(mu_);`，读者用 `std::shared_lock lock(mu_);`，多个读者可以同时进入。 | 并发 |
| H-CON-03 | 写者全局串行、读者并发的总体模型 | `src/core/core.cppm:51`、`128`、`136`、`144` | 所有写操作先拿 `write_mu_`，整个引擎同一时刻只有一个写者。目录读写另用 `catalog_mu_`。写者只在真正改目录的那一小段才拿目录写锁（`engine_impl.cpp:199`）。 | 并发 |
| H-CON-04 | 原子变量与三种内存序 | `src/core/column_store_impl.cpp:87`、`94`、`79`；`src/common/concurrent_bitmap_impl.cpp:43`–`57`、`64` | 唯一的写者读自己的计数用 `relaxed`；写者发布用 `release`；读者读取用 `acquire`。 | 并发 |
| H-CON-05 | 单写者多读者的发布协议 | `src/core/table_impl.cpp:462`–`464`、`545`；`src/core/table.cppm:114` | 写者把数据写进列存与索引后，最后才 `published_rows_.fetch_add(added_rows, std::memory_order_release);`。查询开头读一次 `published_rows_`，只看这个行号以下的数据。读者不需要等待写者。 | 并发 |
| H-CON-06 | 懒分配并用原子指针发布 | `src/common/concurrent_bitmap_impl.cpp:43`–`47`、`64` | 写者 `new Chunk()` 后 `slot.store(chunk, std::memory_order_release);`，读者 `load(acquire)` 看到非空指针时，块的内容一定已经初始化好。 | 并发 |
| H-CON-07 | 锁内只复制 `shared_ptr`，耗时操作放到锁外 | `src/core/table_impl.cpp:570`–`582`；`src/storage/file_wal_impl.cpp:509`–`520` | 查询在 `index_mu_` 读锁内复制索引指针后立刻放锁，再做检索。`FileWal::Replay` 在锁内复制段列表，回调在锁外执行。 | 并发 |
| H-CON-08 | 整体替换索引（读者继续用旧版本） | `src/core/snapshot_impl.cpp:105`–`116` | 重建图时先在旁边建好新图，再持写锁 `swap`。正在进行的查询持有旧图的 `shared_ptr`，不受影响。 | 并发 |
| H-CON-09 | `std::thread` 的创建与 `join` | `src/index/hnsw/hnsw_impl.cpp:208`–`223`；`src/server/main.cpp:87`–`94` | `workers.emplace_back([&] { ... });`，最后逐个 `worker.join();`。 | 并发 |
| H-CON-10 | 用原子计数器给工作线程分发任务 | `src/index/hnsw/hnsw_impl.cpp:207`、`213`–`214` | `std::atomic<size_t> next{1};`，每个线程循环执行 `const auto i = next.fetch_add(1, std::memory_order_relaxed);` 领取下一个下标。源码里没有线程池。 | 并发 |
| H-CON-11 | 分条锁 | `src/index/hnsw/hnsw_impl.cpp:74`–`77`、`84`、`264` | `std::vector<std::mutex> stripes = std::vector<std::mutex>(1024);` 与 `stripes[id % stripes.size()]`。按节点号取模选锁，不同节点的邻接表可以并行修改。 | 并发 |
| H-CON-12 | 按条件决定是否加锁 | `src/index/hnsw/hnsw_impl.cpp:232`、`269` | `auto guard = locks ? std::unique_lock(locks->entry) : std::unique_lock<std::mutex>();`。在线单条插入时 `locks` 为空，得到一个不持有任何锁的 `unique_lock`。 | 并发 |
| H-CON-13 | 加锁读取时先复制一份快照 | `src/index/hnsw/hnsw_impl.cpp:80`–`84` | `ReadNeighbors` 在条带锁内把邻居列表复制到 `snapshot`，放锁之后再遍历，避免遍历途中被别的线程修改。 | 并发 |
| H-CON-14 | `thread_local` 避免共享可变状态 | `src/index/hnsw/hnsw_impl.cpp:293` | 并发查询各用各的访问标记表，所以 `Search` 只需要读锁。 | 并发 |
| H-CON-15 | 日志同步与写入串行化 | `src/storage/file_wal_impl.cpp:478`–`494` | `SyncLocked` 发现 `lsn <= synced_lsn_` 就直接返回，已经同步过的位置不再重复刷盘。 | 并发 |
| H-CON-16 | 用专门的线程同步等待信号 | `src/server/main.cpp:61`–`71`、`87`–`92` | 主线程在创建任何线程之前 `pthread_sigmask(SIG_BLOCK, &signals, nullptr)`，专用线程 `sigwait(&signals, &received)` 取走信号后调用 `server->Shutdown(...)`。这样避免在信号处理函数里做复杂操作。 | 并发 |
| H-CON-17 | 进程之间的互斥 | `src/core/engine_impl.cpp:77`–`84`；`tests/server/hectord_cli_test.cpp:238` | 对数据目录下的 `LOCK` 文件执行 `::flock(fd, LOCK_EX \| LOCK_NB)`，第二个进程打开同一目录会失败。 | 并发 |
| H-CON-18 | 并发测试里的同步工具 | `tests/index/inverted_index_test.cpp:148`–`158`；`tests/core/engine_test.cpp:335`–`373`；`tests/index/hnsw_index_test.cpp:259`、`273` | `std::barrier` 让多个线程同时起跑；`std::promise` 与 `std::future` 传递“已到达某一步”的信号；`std::async(std::launch::async, ...)`；`wait_for` 配合 `std::future_status::timeout` 证明某个操作确实被阻塞；`std::condition_variable` 的带谓词等待。 | 并发 |
| H-CON-19 | 线程消毒器预设 | `CMakePresets.json:40`–`46`、`92`–`94`；`cmake/HectorSanitizers.cmake:13` | `tsan` 预设用 `-fsanitize=thread` 编译，并只运行名字里含 `Concurrent` 的测试。 | 并发 |

## 10. 编译与工程组织（H-BLD）

### 10.1 目录职责

| 目录 | 职责 |
| --- | --- |
| `src/common` | 不依赖其他业务模块的基础设施：行号与 LSN 类型、位图、并发位图、行过滤器、字节流接口、错误处理宏。 |
| `src/distance` | 距离计算。三套实现（标量、自动向量化、NEON）与 int8 量化的数学部分。 |
| `src/index` | 向量索引。稠密的 Flat 与 HNSW，稀疏的 Flat 与倒排，另有内部使用的 Top-K 与 int8 编码。 |
| `src/storage` | 持久化。WAL 抽象接口、文件实现、快照文件读写、内存字节流。 |
| `src/core` | 数据库引擎。库表目录、Schema、列存、表的写入与查询、过滤、融合、WAL 记录编解码、快照内容的保存与加载。 |
| `src/server` | 网络层。gRPC 服务实现、proto 与内部类型互转、状态码转换、`hectord` 的 `main`。 |
| `proto` | 接口定义与代码生成规则。 |
| `cmake` | 可复用的 CMake 模块与一个独立脚本。 |
| `tests` | 与 `src` 同构的测试目录，外加测试构建系统本身的 `tests/build`。 |
| `bench` | 微基准、离线评测工具、冒烟脚本、结果存档、Python 评测。 |
| `clients/python` | 演示用 Python 客户端。 |

### 10.2 库划分与目标依赖图

箭头方向表示“依赖于”。括号里是链接可见性。

```
hectord ──(PRIVATE)──> hector_server, absl::flags, absl::flags_parse, absl::flags_usage, spdlog::spdlog
hector_server ──(PUBLIC)──> hector_core, hector_common, hector_proto
              ──(PRIVATE)──> absl::strings, spdlog::spdlog
hector_core ──(PUBLIC)──> hector_index, hector_storage, hector_common, absl::flat_hash_map
            ──(PRIVATE)──> hector_distance, absl::flat_hash_set, absl::strings, spdlog::spdlog
hector_index ──(PUBLIC)──> hector_common, hector_distance
hector_storage ──(PUBLIC)──> hector_common
               ──(PRIVATE)──> absl::crc32c, absl::strings, spdlog::spdlog
hector_distance ──(PUBLIC)──> hector_common
hector_common ──(PUBLIC)──> absl::status, absl::statusor
hector_proto ──(PUBLIC)──> protobuf::libprotobuf, gRPC::grpc++
```

测试与工具目标：`hector_tests`、`hector_distance_tests`、`hector_server_tests`、`hector_eval_tests`、`hector_bench`、`hector_eval`、`hector_eval_io`。

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-BLD-01 | 每层一个静态库，依赖只能向下 | `src/*/CMakeLists.txt`；`cmake/HectorLayering.cmake:5`–`12` | 上图的依赖关系被写成白名单变量，例如 `set(_hector_layer_allowed_hector_index hector_common hector_distance)`。 | 工程组织 |
| H-BLD-02 | 索引层与存储层互不依赖 | `cmake/HectorLayering.cmake:7`–`8`；`CMakeLists.txt:45`–`47` | 索引不知道 WAL，存储不知道向量。二者由 `hector_core` 组合。`HECTOR_LAYERING_SELFTEST` 选项故意加一条违规依赖，用来验证检查确实会报错。 | 工程组织 |
| H-BLD-03 | `PUBLIC` 与 `PRIVATE` 链接的区别 | `src/core/CMakeLists.txt:20`–`21` | 出现在本库对外接口里的依赖写 `PUBLIC`（例如接口里用到 `flat_hash_map`），只在实现文件里用到的写 `PRIVATE`（例如 `hector_distance`、`spdlog`）。 | 工程组织 |
| H-BLD-04 | 接口文件与实现文件分离 | `src/storage/CMakeLists.txt:2`–`8` | `.cppm` 放进 `FILE_SET CXX_MODULES`，`_impl.cpp` 放进 `PRIVATE` 源文件。改实现文件不会引起依赖方重新编译。 | 工程组织 |
| H-BLD-05 | 翻译单元、目标文件、静态库、可执行文件的关系 | `src/server/CMakeLists.txt:2`、`9` | `add_library(hector_server STATIC ...)` 产出静态库；`add_executable(hectord main.cpp)` 把它与依赖链接成可执行文件。 | 工程组织 |
| H-BLD-06 | 统一的编译选项函数 | `CMakeLists.txt:24`–`35` | 每个目标都调用 `hector_target_defaults`，得到 C++20、`-mcpu=native -ffp-contract=on`、`-Wall -Wextra -Wpedantic -Werror` 与消毒器选项。生成代码传 `GENERATED` 跳过警告即错误。 | 工程组织 |
| H-BLD-07 | 三套构建配置 | `CMakePresets.json:20`–`46` | `debug`（Debug 加地址与未定义行为消毒器）、`release`、`tsan`（RelWithDebInfo 加线程消毒器）。构建目录是 `build/<预设名>`。 | 工程组织 |
| H-BLD-08 | 消毒器的含义与互斥关系 | `cmake/HectorSanitizers.cmake:4`–`14` | ASan 查内存越界与释放后使用，UBSan 查未定义行为，TSan 查数据竞争。ASan 与 TSan 不能同时开，配置期直接报错。 | 工程组织 |
| H-BLD-09 | 代码格式规范 | `.clang-format:1`–`4`；`cmake/HectorTooling.cmake:29`–`31` | LLVM 风格，缩进 4 个空格，行宽 150。`hector_format_check` 目标以 `--dry-run --Werror` 运行。 | 工程组织 |
| H-BLD-10 | 静态检查规范 | `.clang-tidy:2`–`13`；`cmake/HectorTooling.cmake:34`–`42` | 启用 `bugprone-*`、`performance-*`、`modernize-use-override`、`modernize-use-nullptr`、`readability-braces-around-statements`，全部警告视为错误。每个源文件对应一个自定义目标。 | 工程组织 |
| H-BLD-11 | 编译数据库 | `CMakePresets.json:16`；`cmake/HectorTooling.cmake:39` | `CMAKE_EXPORT_COMPILE_COMMANDS` 生成 `compile_commands.json`，clang-tidy 通过 `-p` 读取它。 | 工程组织 |
| H-BLD-12 | 可执行文件统一输出到构建目录根 | `CMakeLists.txt:38` | 所以 README 里的命令是 `build/release/hectord`、`build/release/hector_bench`。 | 工程组织 |
| H-BLD-13 | 浮点相关的编译选项会影响结果 | `CMakeLists.txt:30`；`bench/results/cpp-packages.md:49` | `-ffp-contract=on` 允许把乘加合并成一条融合乘加指令；`-mcpu=native` 让编译器使用本机全部指令。 | 工程组织 |

## 11. CMake（H-CMK）

以下逐条列出仓库里实际出现的命令、变量、属性、生成器表达式与预设字段。

### 11.1 命令

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-CMK-01 | `cmake_minimum_required` 的版本区间写法 | `CMakeLists.txt:1` | `cmake_minimum_required(VERSION 3.28...3.31)` | CMake |
| H-CMK-02 | `project` | `CMakeLists.txt:2` | `project(Hector VERSION 0.0.1 LANGUAGES CXX)` | CMake |
| H-CMK-03 | `set` 普通变量、列表变量、缓存变量 | `CMakeLists.txt:4`；`cmake/HectorLayering.cmake:14`；`cmake/HectorDeps.cmake:27` | `set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)` 用来在引入第三方项目之前覆盖它的选项。 | CMake |
| H-CMK-04 | `option` | `CMakeLists.txt:9`–`11` | `option(HECTOR_ENABLE_TSAN "Enable TSan for Hector targets" OFF)` | CMake |
| H-CMK-05 | `list` 的子命令 | `CMakeLists.txt:7`；`cmake/HectorTooling.cmake:24`；`cmake/check_gitignore.cmake:33`、`40`；`bench/eval_smoke.cmake:39`–`55` | `APPEND`、`FILTER ... EXCLUDE REGEX`、`FIND`、`JOIN`、`LENGTH`、`GET`、`POP_FRONT`。 | CMake |
| H-CMK-06 | `include` 模块与 `CMAKE_MODULE_PATH` | `CMakeLists.txt:7`、`15`–`20`；`tests/CMakeLists.txt:1` | 先把 `cmake/` 加入搜索路径，再 `include(HectorDeps)`；`include(GoogleTest)`、`include(FetchContent)` 是 CMake 自带模块。 | CMake |
| H-CMK-07 | `function`、`endfunction` 与参数 | `CMakeLists.txt:24`–`35`；`tests/build/CMakeLists.txt:29`–`39` | 具名参数 `target`，多余参数通过 `${ARGN}` 取得。 | CMake |
| H-CMK-08 | `cmake_parse_arguments` | `CMakeLists.txt:25` | `cmake_parse_arguments(PARSE_ARGV 1 _arg "GENERATED" "" "")` 解析出布尔开关 `_arg_GENERATED`。 | CMake |
| H-CMK-09 | `add_subdirectory` | `CMakeLists.txt:40`–`43`；`src/CMakeLists.txt:1`–`6` | 顺序是 `proto`、`src`、`tests`、`bench`。 | CMake |
| H-CMK-10 | `add_library` 与 `add_executable` | `src/common/CMakeLists.txt:1`；`src/server/CMakeLists.txt:2`、`9`；`tests/CMakeLists.txt:3` | 可以先声明不带源文件的目标，再由子目录用 `target_sources` 追加。 | CMake |
| H-CMK-11 | `target_sources` 与模块文件集 | `src/common/CMakeLists.txt:2`–`8`；`src/index/CMakeLists.txt:8` | `PUBLIC FILE_SET CXX_MODULES FILES ...`；具名私有文件集 `PRIVATE FILE_SET index_private TYPE CXX_MODULES FILES top_k.cppm hnsw/int8.cppm`。 | CMake |
| H-CMK-12 | `target_link_libraries` | `src/core/CMakeLists.txt:20`–`21` | 链接的是带命名空间的导入目标，例如 `absl::flat_hash_map`、`spdlog::spdlog`、`GTest::gtest_main`、`benchmark::benchmark_main`。 | CMake |
| H-CMK-13 | `target_include_directories` | `src/server/CMakeLists.txt:3`；`proto/CMakeLists.txt:27` | `PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"`；`SYSTEM PUBLIC "${_hector_proto_out}"`。 | CMake |
| H-CMK-14 | `target_compile_options` 与 `target_link_options` | `CMakeLists.txt:30`、`32`；`cmake/HectorSanitizers.cmake:19`–`20`；`cmake/HectorDeps.cmake:57`、`59` | 消毒器选项必须同时加到编译与链接。还可以给第三方目标补选项，例如 `target_compile_options(spdlog PRIVATE -include cstdlib)`。 | CMake |
| H-CMK-15 | `target_compile_definitions` | `cmake/HectorSanitizers.cmake:28`；`tests/server/CMakeLists.txt:9`–`10` | 定义预处理宏，值里可以嵌生成器表达式。 | CMake |
| H-CMK-16 | `set_target_properties` 与 `get_target_property` | `CMakeLists.txt:26`–`29`；`cmake/HectorLayering.cmake:22` | 设置 `CXX_STANDARD`、`CXX_STANDARD_REQUIRED`、`CXX_EXTENSIONS`；读取 `LINK_LIBRARIES` 属性做分层检查。 | CMake |
| H-CMK-17 | `find_package` 的 CONFIG 模式与失败提示 | `cmake/HectorDeps.cmake:7`–`20` | `find_package(gRPC CONFIG)` 之后检查 `gRPC_FOUND`，失败时 `message(FATAL_ERROR "gRPC not found: run 'brew install grpc'")`。 | CMake |
| H-CMK-18 | `find_program` | `cmake/HectorTooling.cmake:4`、`10`–`11` | `find_program(HECTOR_CLANG_TIDY_EXE NAMES clang-tidy PATHS /opt/homebrew/opt/llvm/bin ...)` | CMake |
| H-CMK-19 | `FetchContent_Declare` 与 `FetchContent_MakeAvailable` | `cmake/HectorDeps.cmake:28`、`40`、`48`、`54` | 参数有 `GIT_REPOSITORY`、`GIT_TAG`、`GIT_SHALLOW TRUE`、`SYSTEM`。配置期下载源码并把对方的目标并入本项目。 | CMake |
| H-CMK-20 | `add_custom_command(OUTPUT ...)` | `proto/CMakeLists.txt:13`–`24` | 声明“这些文件由这条命令生成”。子参数有 `OUTPUT`、多个 `COMMAND`、`DEPENDS`、`COMMENT`、`VERBATIM`。 | CMake |
| H-CMK-21 | `add_custom_target` 与 `add_dependencies` | `cmake/HectorTooling.cmake:29`–`42`；`tests/server/CMakeLists.txt:8` | 定义不产出文件的命令型目标；`add_dependencies(hector_server_tests hectord)` 只规定构建先后，不产生链接关系。 | CMake |
| H-CMK-22 | `file` 的子命令 | `cmake/HectorTooling.cmake:18`、`36`；`cmake/check_gitignore.cmake:25`；`bench/eval_smoke.cmake:19`、`38` | `GLOB_RECURSE ... CONFIGURE_DEPENDS`、`RELATIVE_PATH`、`STRINGS ... ENCODING UTF-8`、`REMOVE`。 | CMake |
| H-CMK-23 | `string` 的子命令 | `cmake/HectorTooling.cmake:37`；`cmake/check_gitignore.cmake:28`；`bench/bench_smoke.cmake:16`、`23`–`24` | `MAKE_C_IDENTIFIER`、`STRIP`、`REGEX MATCH`、`REPLACE`。把换行替换成分号是把多行文本变成列表的惯用法。 | CMake |
| H-CMK-24 | `foreach` 的两种形式与 `continue` | `cmake/HectorLayering.cmake:18`–`28`；`bench/CMakeLists.txt:30`、`68`；`cmake/HectorTooling.cmake:17` | `foreach(x IN LISTS 变量)`、`foreach(x IN ITEMS a b c)`、`foreach(dir src tests bench)`。 | CMake |
| H-CMK-25 | `if` 的条件运算符 | `cmake/HectorLayering.cmake:19`、`27`、`30`；`cmake/check_gitignore.cmake:6`、`10`、`34`；`bench/bench_smoke.cmake:5`、`11`；`bench/eval_smoke.cmake:66`–`67` | `NOT`、`AND`、`OR`、`TARGET`、`DEFINED`、`EXISTS`、`MATCHES`、`IN_LIST`、`STREQUAL`、`EQUAL`、`GREATER`、`GREATER_EQUAL`，以及 `elseif`。 | CMake |
| H-CMK-26 | `message` 的级别 | `cmake/HectorDeps.cmake:9`、`22` | `FATAL_ERROR` 终止配置，`STATUS` 只打印信息。 | CMake |
| H-CMK-27 | `math(EXPR ...)` | `bench/bench_smoke.cmake:28` | `math(EXPR matched_lines "${matched_lines} + 1")` | CMake |
| H-CMK-28 | `execute_process` | `bench/bench_smoke.cmake:3`；`bench/eval_smoke.cmake:2` | 在脚本执行时运行外部程序，用 `RESULT_VARIABLE`、`OUTPUT_VARIABLE`、`ERROR_VARIABLE` 接住结果。 | CMake |
| H-CMK-29 | 函数向调用者返回值 | `bench/eval_smoke.cmake:7`、`50` | `set(output "${out}" PARENT_SCOPE)`；`return()` 提前结束。 | CMake |
| H-CMK-30 | `get_filename_component` | `cmake/check_gitignore.cmake:7` | `get_filename_component(HECTOR_GITIGNORE "${CMAKE_CURRENT_LIST_DIR}/../.gitignore" ABSOLUTE)` | CMake |
| H-CMK-31 | `enable_testing`、`add_test`、`set_tests_properties` | `CMakeLists.txt:39`；`tests/build/CMakeLists.txt:4`–`9`、`69`–`76` | `add_test(NAME ... COMMAND ... WORKING_DIRECTORY ...)`。属性有 `PASS_REGULAR_EXPRESSION`、`FAIL_REGULAR_EXPRESSION`、`LABELS`。 | CMake |
| H-CMK-32 | `gtest_discover_tests` | `tests/CMakeLists.txt:21`–`22`；`bench/CMakeLists.txt:62` | 构建后运行测试程序列出全部用例，把每个用例注册成一个 CTest 测试。 | CMake |
| H-CMK-33 | 脚本模式 `cmake -P` 与 `-D` 传参 | `bench/CMakeLists.txt:6`–`7`、`69`–`70`；`cmake/check_gitignore.cmake:4` | `COMMAND "${CMAKE_COMMAND}" "-DBENCH=$<TARGET_FILE:hector_bench>" ... -P bench_smoke.cmake`。用 CMake 脚本写可移植的测试断言。 | CMake |
| H-CMK-34 | 在测试里重新配置整个工程 | `tests/build/CMakeLists.txt:17`–`34`、`53` | `cmake --fresh -S 源目录 -B 新目录` 加上故意错误的参数，断言配置失败并输出预期提示。为避免联网使用 `FETCHCONTENT_FULLY_DISCONNECTED` 与 `FETCHCONTENT_SOURCE_DIR_<名字>`，用 `CMAKE_DISABLE_FIND_PACKAGE_gRPC` 模拟依赖缺失。 | CMake |
| H-CMK-35 | 向 Ninja 查询某个目标的构建命令 | `tests/build/CMakeLists.txt:5` | `"${CMAKE_MAKE_PROGRAM}" -C "${PROJECT_BINARY_DIR}" -t commands hector_distance_tests` | CMake |

### 11.2 变量、生成器表达式与预设

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-CMK-36 | 语言标准变量 | `CMakeLists.txt:4`–`6` | `CMAKE_CXX_STANDARD 20`、`CMAKE_CXX_STANDARD_REQUIRED ON`、`CMAKE_CXX_EXTENSIONS OFF`。 | CMake |
| H-CMK-37 | 路径类变量 | `CMakeLists.txt:7`、`38`；`proto/CMakeLists.txt:4`、`6`；`cmake/check_gitignore.cmake:7` | `PROJECT_SOURCE_DIR`、`PROJECT_BINARY_DIR`、`CMAKE_CURRENT_SOURCE_DIR`、`CMAKE_CURRENT_BINARY_DIR`、`CMAKE_CURRENT_LIST_DIR`、`CMAKE_RUNTIME_OUTPUT_DIRECTORY`。 | CMake |
| H-CMK-38 | 工具类变量 | `proto/CMakeLists.txt:15`；`tests/build/CMakeLists.txt:5` | `CMAKE_COMMAND`（CMake 自身的路径，配合 `-E make_directory`）、`CMAKE_MAKE_PROGRAM`。 | CMake |
| H-CMK-39 | `find_package` 与 FetchContent 产生的变量 | `cmake/HectorDeps.cmake:8`、`22`；`tests/build/CMakeLists.txt:24` | `absl_FOUND`、`gRPC_VERSION`、`gRPC_DIR`、`googletest_SOURCE_DIR`。 | CMake |
| H-CMK-40 | 用变量名拼接实现“字典” | `cmake/HectorLayering.cmake:30` | `if(NOT _dep IN_LIST _hector_layer_allowed_${_target})`，变量名的后半段由另一个变量决定。 | CMake |
| H-CMK-41 | 生成器表达式 `$<TARGET_FILE:目标>` | `proto/CMakeLists.txt:20`；`tests/server/CMakeLists.txt:10`；`bench/CMakeLists.txt:7`、`70` | 这是仓库里唯一用到的一种生成器表达式。它在生成构建文件时才被替换成目标产物的完整路径。 | CMake |
| H-CMK-42 | 把可执行目标名直接用作命令 | `proto/CMakeLists.txt:16`、`22` | `COMMAND protobuf::protoc` 会自动换成该导入目标的可执行文件路径，并且出现在 `DEPENDS` 里。 | CMake |
| H-CMK-43 | 预设文件的结构 | `CMakePresets.json:2`、`8`–`18` | `version: 6`；隐藏的 `base` 预设规定 `generator: Ninja`、`binaryDir: ${sourceDir}/build/${presetName}`、`cacheVariables`。 | CMake |
| H-CMK-44 | 预设继承与缓存变量 | `CMakePresets.json:20`–`46` | `inherits: base`；各预设设置 `CMAKE_BUILD_TYPE` 与两个消毒器开关。 | CMake |
| H-CMK-45 | 用预设指定编译器，没有独立工具链文件 | `CMakePresets.json:15` | `CMAKE_CXX_COMPILER` 固定为 `/opt/homebrew/opt/llvm/bin/clang++`。仓库里没有 `toolchain.cmake`。 | CMake |
| H-CMK-46 | 构建预设与测试预设 | `CMakePresets.json:52`–`94` | `buildPresets` 可限定 `targets`；`testPresets` 里有 `output.outputOnFailure`、`environment`（`ASAN_OPTIONS`、`UBSAN_OPTIONS`）、`filter.include.name`。 | CMake |
| H-CMK-47 | 预设对应的命令行 | `README.md`（构建一节）；`bench/results/c1-simd-distance.md:27` | `cmake --preset release`、`cmake --build --preset release --target hector_bench`、`ctest --preset debug`。 | CMake |

### 11.3 代码生成步骤

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-CMK-48 | 从 proto 生成 C++ 与 gRPC 代码的完整流程 | `proto/CMakeLists.txt:4`–`29` | 第一步列出四个将要生成的文件。第二步用 `add_custom_command` 调用 `protoc`，参数为 `--proto_path`、`--cpp_out`、`--grpc_out`、`--plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>`。第三步用这四个文件建静态库 `hector_proto`。只要有目标依赖 `hector_proto`，构建时就会先触发生成。 | CMake |
| H-CMK-49 | Python 端的生成步骤 | `clients/python/scripts/gen_proto.sh:13`–`17` | `python -m grpc_tools.protoc -I proto --python_out=... --grpc_python_out=... proto/hector/v1/hector.proto`，生成结果放在不入库的 `_gen/` 目录。 | CMake |

## 12. 第三方依赖（H-DEP）

| 编号 | 依赖是什么 | 怎么引入 | 在哪用 | 用到的接口 | 领域 |
| --- | --- | --- | --- | --- | --- |
| H-DEP-01 | Abseil 的状态类型 | Homebrew 安装，`find_package(absl CONFIG)`（`cmake/HectorDeps.cmake:7`），链接 `absl::status`、`absl::statusor` | 全部模块 | `absl::Status`、`absl::StatusOr<T>`、`absl::OkStatus()`、各 `XxxError()` 构造函数、`absl::IsDataLoss()`、`absl::IsNotFound()`、`status.code()`、`raw_code()`、`message()`、`ToString()`、`absl::StatusCodeToString()`、`absl::ErrnoToStatus()` | 依赖 |
| H-DEP-02 | Abseil 的字符串工具 | 链接 `absl::strings` | `src/storage/file_wal_impl.cpp:96`；全部错误信息 | `absl::StrCat`（`src` 内 102 次）、`absl::SimpleAtoi` | 依赖 |
| H-DEP-03 | Abseil 的哈希容器 | 链接 `absl::flat_hash_map`、`absl::flat_hash_set` | `src/core/api.cppm:29`、`85`；`src/core/table.cppm:118`；`src/core/table_impl.cpp:374`；`src/core/fusion_impl.cpp:24` | `find`、`insert`、`insert_or_assign`、`emplace`、`at`、`operator[]` | 依赖 |
| H-DEP-04 | Abseil 的 CRC32C | 链接 `absl::crc32c` | `src/storage/file_wal_impl.cpp:55`、`254` | `absl::ComputeCrc32c`、`absl::ExtendCrc32c`、`absl::crc32c_t` | 依赖 |
| H-DEP-05 | Abseil 的命令行参数 | 链接 `absl::flags`、`absl::flags_parse`、`absl::flags_usage` | `src/server/main.cpp:30`–`31`、`50`、`105`–`106` | `ABSL_FLAG`、`absl::GetFlag`、`absl::SetProgramUsageMessage`、`absl::ParseCommandLine` | 依赖 |
| H-DEP-06 | Protocol Buffers | Homebrew 安装，`find_package(Protobuf CONFIG)`，链接 `protobuf::libprotobuf`，构建时运行 `protobuf::protoc` | `src/server/proto_convert.cpp`；`tests/build/proto_smoke_test.cpp` | 生成类的 `name()`、`set_x()`、`mutable_x()`、`add_x()`、`has_seed()`、`kind_case()`；`google::protobuf::RepeatedPtrField`、`Map`；`Reserve`、`Add(begin, end)`；`SerializeToString`、`ParseFromString`、`ByteSizeLong`、`MessageDifferencer` | 依赖 |
| H-DEP-07 | gRPC | Homebrew 安装，`find_package(gRPC CONFIG)`，链接 `gRPC::grpc++`，生成时用 `gRPC::grpc_cpp_plugin` | `src/server/hector_service.cpp`；`tests/server/service_integration_test.cpp:182`–`194` | `grpc::Status`、`grpc::StatusCode`、`grpc::ServerContext`、`grpc::ServerBuilder` 的 `AddListeningPort`、`SetMaxReceiveMessageSize`、`SetMaxSendMessageSize`、`AddChannelArgument`、`RegisterService`、`BuildAndStart`；`grpc::Server` 的 `Wait`、`Shutdown`、`InProcessChannel`；客户端的 `NewStub`、`grpc::ClientContext`、`grpc::CreateCustomChannel`、`grpc::ChannelArguments` | 依赖 |
| H-DEP-08 | spdlog 日志库 | FetchContent 下载 v1.15.3（`cmake/HectorDeps.cmake:48`），链接 `spdlog::spdlog` | `src/storage/file_wal_impl.cpp:402`、`578`；`src/server/hector_service.cpp:26`；`src/server/main.cpp:110` | `spdlog::info`、`warn`、`error`，格式串里用 `{}` 占位；`spdlog::set_default_logger`、`spdlog::stderr_color_mt`；测试里的 `ostream_sink_mt` 与 `ringbuffer_sink_mt` 用来捕获日志 | 依赖 |
| H-DEP-09 | GoogleTest 与 GoogleMock | FetchContent 下载 v1.17.0（`cmake/HectorDeps.cmake:28`），链接 `GTest::gtest_main`、`GTest::gmock` | `tests/` 全部 | 见 H-TST 一节 | 依赖 |
| H-DEP-10 | Google Benchmark | FetchContent 下载 v1.9.4（`cmake/HectorDeps.cmake:40`），链接 `benchmark::benchmark_main` | `bench/distance_kernel_bench.cpp`；`bench/flat_index_bench.cpp` | `benchmark::State`、`state.range(n)`、`benchmark::DoNotOptimize`、`SetItemsProcessed`、`BENCHMARK(...)->ArgsProduct(...)->ArgNames(...)` | 依赖 |
| H-DEP-11 | ARM NEON 指令集内建函数 | 编译器自带头文件 `<arm_neon.h>`（`src/distance/metric_neon_impl.cpp:3`） | `src/distance/metric_neon_impl.cpp` | 类型 `float32x4_t`、`int32x4_t`；函数 `vld1q_f32`、`vsubq_f32`、`vfmaq_f32`、`vaddq_f32`、`vdupq_n_f32`、`vaddvq_f32`、`vld1q_s8`、`vdotq_s32`、`vdupq_n_s32`、`vaddvq_s32` | 依赖 |
| H-DEP-12 | POSIX 与 macOS 系统接口 | 系统头文件 | `src/storage/file_wal_impl.cpp`；`src/core/engine_impl.cpp`；`src/server/main.cpp`；`tests/server/hectord_cli_test.cpp`；`bench/hector_eval.cpp` | `open`、`close`、`fsync`、`fcntl(F_FULLFSYNC)`、`fileno`、`fstat`、`mmap`、`munmap`、`unlink`、`flock`、`sigaction`、`sigemptyset`、`sigaddset`、`pthread_sigmask`、`sigwait`、`posix_spawn` 系列、`pipe`、`poll`、`waitpid`、`kill`、`getrusage`、`pthread_set_qos_class_self_np` | 依赖 |
| H-DEP-13 | Python 端依赖 | `clients/python/pyproject.toml:10`–`19`；`bench/hybrid/requirements.txt`；`bench/scripts/requirements.txt` | `clients/python`、`bench/hybrid`、`bench/scripts` | `grpcio==1.85.1`、`protobuf>=7.35.1,<8`、`grpcio-tools`、`pytest`、`sentence-transformers`、`numpy`、`pyarrow` | 依赖 |

需要说明的是，仓库没有使用 vcpkg 或 Conan。依赖只有 Homebrew 加 `find_package`、FetchContent 两种引入方式。

## 13. 测试与基准（H-TST）

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-TST-01 | 最简单的测试 `TEST` 与两类断言 | `tests/distance/metric_test.cpp:18`–`21` | `EXPECT_*` 失败后继续执行，`ASSERT_*` 失败后立即结束当前用例。仓库里 `EXPECT_EQ` 用了 639 次，`ASSERT_TRUE` 用了 360 次。 | 测试 |
| H-TST-02 | 测试夹具 `TEST_F` | `tests/core/engine_test.cpp:72`–`95` | `class EngineTest : public ::testing::Test`，在 `SetUp()` 里为每个用例准备一个新的引擎与 `FakeWal`。 | 测试 |
| H-TST-03 | 参数化测试 | `tests/core/schema_test.cpp:114`–`150` | `TestWithParam<InvalidSchemaCase>`、`TEST_P`、`INSTANTIATE_TEST_SUITE_P(Cases, SchemaTest, ::testing::ValuesIn(InvalidCases()), ...)`，并用 `PrintTo` 给每个用例起可读的名字。 | 测试 |
| H-TST-04 | GoogleMock 匹配器 | `tests/core/engine_test.cpp:32`–`33`、`100`、`243` | `EXPECT_THAT(*tables, ElementsAre("docs"));`、`HasSubstr("rows[1]")`。仓库只用了匹配器，没有用模拟类。 | 测试 |
| H-TST-05 | 浮点比较断言 | `tests/distance/metric_test.cpp:21`；`tests/distance/distance_kernel_test.cpp:90`、`99` | `EXPECT_FLOAT_EQ`；`EXPECT_NEAR(值, 参考值, 误差上界)`，误差上界按 `(dim + 2) * FLT_EPSILON` 乘以参考值算出。 | 测试 |
| H-TST-06 | `SCOPED_TRACE` 标注循环里的失败位置 | `tests/distance/distance_kernel_test.cpp:69`–`77` | 在多层循环里依次写 `SCOPED_TRACE(dim);`、`SCOPED_TRACE(sample);`、`SCOPED_TRACE(kernel.name);`。 | 测试 |
| H-TST-07 | 手写替身代替模拟框架 | `tests/core/fake_wal.h:27`–`199`；`tests/index/fake_accessors.h:18`–`57` | `FakeWal` 记录事件序列，并能通过 `append_error_`、`sync_error_` 注入失败。`GetCounter` 统计每一行被读取的次数。 | 测试 |
| H-TST-08 | 用事件序列断言执行顺序 | `tests/core/engine_test.cpp:155`、`216` | 测试 `WriteOrderIsAppendSyncApplyPublish` 断言事件依次为 `Append`、`SyncUpTo`，然后才是内存修改与发布。 | 测试 |
| H-TST-09 | 死亡测试模拟进程崩溃 | `tests/core/engine_replay_test.cpp:247`–`256` | `ASSERT_EXIT(..., ::testing::ExitedWithCode(0), "")` 在子进程里写入数据后调用 `std::_Exit`，不执行任何析构，然后父进程重新打开目录验证恢复结果。 | 测试 |
| H-TST-10 | 临时目录与当前用例信息 | `tests/core/engine_replay_test.cpp:110`–`111` | `::testing::TempDir()` 与 `::testing::UnitTest::GetInstance()->current_test_info()->name()` 拼出每个用例独立的目录。 | 测试 |
| H-TST-11 | 持久化层的故障注入与损坏测试 | `tests/storage/file_wal_test.cpp:262`、`278`、`328`、`440`、`456`、`473` | 人为截断文件尾部、改坏魔数、制造 LSN 断档、让写入返回错误，分别断言截断恢复或返回 `DataLoss`。 | 测试 |
| H-TST-12 | 二进制布局的逐字节断言 | `tests/storage/byte_io_test.cpp:49`–`52` | `EXPECT_EQ(writer.data(), std::string("\x04\x03\x02\x01", 4));` 证明 `0x01020304` 按小端序写出。 | 测试 |
| H-TST-13 | 以精确算法为基准验证近似算法 | `tests/index/hnsw_index_test.cpp:197`–`199`；`tests/index/inverted_index_test.cpp:98` | HNSW 的召回率与 Flat 的结果对比，要求不低于 0.95。WAND 的结果必须与逐项累加完全一致。 | 测试 |
| H-TST-14 | 进程内 gRPC 集成测试 | `tests/server/service_integration_test.cpp:155`–`194`、`637`–`640` | `server_->InProcessChannel({})` 不走真实网络。另有走真实端口的用例验证超过消息大小上限时返回 `RESOURCE_EXHAUSTED`。 | 测试 |
| H-TST-15 | 启动真实可执行文件的命令行测试 | `tests/server/hectord_cli_test.cpp:41`–`160`、`193`、`221`、`238` | 用 `posix_spawn` 启动 `hectord`，通过管道读它的标准错误，发 `SIGTERM` 并用 `waitpid` 检查退出码。覆盖参数非法、端口占用、同一目录重复启动。 | 测试 |
| H-TST-16 | 编译期测试 | `tests/build/proto_smoke_test.cpp:21`–`33`；`tests/common/types_test.cpp:12`–`14` | 用 `static_assert` 锁定 14 个 RPC 的签名与常量取值，条件不成立时文件无法编译。 | 测试 |
| H-TST-17 | 把构建系统本身纳入测试 | `tests/build/CMakeLists.txt:41`–`96`；`tests/build/fixtures/bad_format.cc` | 配置测试（消毒器互斥、缺少工具、缺少 gRPC、分层违规）、格式测试（含一个故意写坏的样本）、静态检查测试，分别带 `configure` 与 `quality` 标签。 | 测试 |
| H-TST-18 | 微基准的写法 | `bench/distance_kernel_bench.cpp:24`–`39`；`bench/flat_index_bench.cpp:50`–`68` | `for (auto _ : state)` 循环体是被测代码；`benchmark::DoNotOptimize` 防止结果被优化掉；参数组合由 `ArgsProduct` 展开。 | 基准 |
| H-TST-19 | 基准结果的读法 | `bench/results/c1-simd-distance.md:33`、`89`–`95` | 每个用例重复 5 次取中位数，使用 `cpu_time`；倍数等于标量耗时除以 NEON 耗时；Debug 构建带消毒器，数字无效；变异系数用来判断数据质量。 | 基准 |
| H-TST-20 | 基准冒烟测试 | `bench/CMakeLists.txt:6`–`47`；`bench/bench_smoke.cmake` | CTest 用极短时间运行基准程序，脚本检查退出码、禁止出现的字样、必须出现的用例名与用例数。 | 基准 |
| H-TST-21 | 离线评测工具与指标 | `bench/hector_eval.cpp:216`、`240`、`283`–`286`、`303`、`402` | 子命令 `synth`、`gt`、`run`、`parallel`、`quant`、`check`。指标有召回率、每秒查询数、P50 与 P99 延迟（最近秩法）、建图时间、常驻内存（`getrusage`）。并发测量用 `std::barrier` 让线程同时开始。 | 基准 |
| H-TST-22 | 向量数据集文件格式 | `bench/eval_io_impl.cpp:20`–`41`；`bench/scripts/prepare_cohere.py:32`–`38` | fvecs 与 ivecs 格式：每条记录先是 4 字节小端整数表示维度，后面跟相应个数的 4 字节元素。 | 基准 |
| H-TST-23 | Python 端测试 | `clients/python/tests/conftest.py:40`–`80`；`clients/python/tests/test_chunking.py:8`；`bench/hybrid/test_evaluate.py:41`–`49` | pytest 夹具启动真实 `hectord` 并轮询日志等待 `listening on`；用记录请求的替身存根或 `unittest.mock.Mock` 代替网络。 | 测试 |
| H-TST-24 | 检索质量评测 | `bench/hybrid/evaluate.py:84`–`89`、`151`–`155`；`bench/hybrid/README.md:44`–`46` | 用 BEIR SciFact 数据集计算 nDCG@10，比较稠密检索、BM25 与两者融合。 | 基准 |

## 14. 数据库与向量检索设计（H-DB）

### 14.1 服务层与接口

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-DB-01 | 接口全貌：14 个一元 RPC | `proto/hector/v1/hector.proto:11`–`25` | 库管理三个、表管理四个、数据读写五个（`Insert`、`Upsert`、`Delete`、`Get`、`Search`）、运维两个（`CreateSnapshot`、`GetStats`）。 | 数据库设计 |
| H-DB-02 | proto3 的建模手法 | `proto/hector/v1/hector.proto:77`、`82`、`86`、`102`–`103` | 枚举零值固定为 `*_UNSPECIFIED`；`oneof kind` 表示“几选一”；`map<string, Value> fields` 表示一行的各列；`optional uint64 seed` 用来区分“没填”与“填了 0”。 | 数据库设计 |
| H-DB-03 | 服务层只做三件事 | `src/server/hector_service.cpp:91`–`100` | 把 proto 消息转成内部类型、调用引擎、把结果与状态转回 proto。业务校验全部在引擎层。 | 数据库设计 |
| H-DB-04 | 边界转换层与带路径的校验错误 | `src/server/proto_convert.cpp:138`–`154`、`168`–`180`、`353` | `switch (proto.kind_case())` 处理 `oneof`，没设值时走 `KIND_NOT_SET` 分支返回错误。内部类型不依赖 protobuf。 | 数据库设计 |
| H-DB-05 | 服务进程的启动与优雅关闭 | `src/server/main.cpp:49`–`97` | 解析参数、屏蔽信号、打开引擎、启动服务、等待信号、带 3 秒期限 `Shutdown`、按顺序销毁。 | 数据库设计 |
| H-DB-06 | 消息大小上限与客户端分块 | `src/server/hector_service.cpp`（`StartServer`）；`clients/python/hector_client/client.py:159`–`181` | 服务端设置收发上限。Python 客户端按序列化字节数与行数把一次大写入拆成多个请求，并明确说明多个请求之间不具有原子性。 | 数据库设计 |

### 14.2 引擎、目录与表

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-DB-07 | 两级目录：库与表 | `src/core/core.cppm:145`；`src/core/table.cppm:122`–`123` | `std::map<std::string, Database, std::less<>> databases_;`，每个 `Database` 里是 `std::map<std::string, std::shared_ptr<Table>, std::less<>> tables;`。用有序容器是为了列表接口按字典序返回。 | 数据库设计 |
| H-DB-08 | Schema 与列类型 | `src/core/api.cppm:40`–`57`、`68`；`src/core/schema_impl.cpp:25`–`31`、`170` | 一列是稠密向量、稀疏向量、标量三者之一。`Schema::Create` 校验名字规则、列数上限 256、维度上限 4096 等，并填入默认值（HNSW 的 M 为 16，建图宽度为 200）。 | 数据库设计 |
| H-DB-09 | 行号、主键与容量上限 | `src/common/types.cppm:12`、`17`；`src/core/table.cppm:118` | 内部用 32 位行号 `RowId`，单表上限 `1U << 24U` 即 16777216 行。主键到行号的映射是 `absl::flat_hash_map<std::string, RowId> pk_to_row_;`。 | 数据库设计 |
| H-DB-10 | 只追加的列式存储 | `src/core/columns.cppm:26`–`94`；`src/core/column_store_impl.cpp:86`–`94` | 每列单独存放，新行只追加在末尾。更新一行的做法是追加新行并把旧行标记为删除。 | 数据库设计 |
| H-DB-11 | 墓碑与逻辑删除 | `src/core/table.cppm:112`；`src/common/bitmap.cppm:50`；`src/core/table_impl.cpp:455`–`464` | 删除只是在并发位图 `tombstones_` 里置位，数据与索引项都不立即移除。 | 数据库设计 |
| H-DB-12 | 写入的两阶段：准备与应用 | `src/core/table.cppm:31`–`33`；`src/core/table_impl.cpp:362`、`410`、`462` | `PrepareInsert` 只做校验与归一化，不改任何状态；日志落盘之后才 `ApplyInsert` 与 `Publish`。`PrepareMode` 区分在线写入与回放。 | 数据库设计 |
| H-DB-13 | 行可见性规则 | `src/common/common.cppm:15`–`34`；`src/core/table_impl.cpp:566` | 一行对查询可见需要同时满足三条：行号小于已发布行数、没有墓碑、通过标量过滤。`RowFilter` 把这三条封装成 `Allows(id)`。 | 数据库设计 |
| H-DB-14 | 写入时的输入校验 | `src/core/table_impl.cpp:34`–`37`、`46`–`55`、`76`–`158` | 单批最多 100000 行，主键最长 256 字节；向量元素必须有限；稀疏向量下标必须严格递增；余弦度量的向量在写入时归一化。 | 数据库设计 |

### 14.3 WAL、快照与恢复

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-DB-15 | 预写日志的抽象接口 | `src/storage/storage.cppm:31`–`48` | `Append` 返回日志序列号 LSN，`SyncUpTo` 保证某个 LSN 之前的记录已落盘，`Replay` 从某个 LSN 之后重放，另有 `Rotate`、`SaveSnapshot`、`LoadSnapshot`。 | 数据库设计 |
| H-DB-16 | 日志记录的二进制布局 | `src/storage/file_wal_impl.cpp:50`–`51`、`466`–`473` | 记录头共 22 字节：4 字节载荷长度、8 字节 LSN、2 字节类型、4 字节头部 CRC、4 字节载荷 CRC，后面跟载荷。全部小端序。 | 数据库设计 |
| H-DB-17 | 段文件、魔数与版本 | `src/storage/file_wal_impl.cpp:46`–`47`、`65`、`438`–`440` | 每个段文件以 6 字节头开始：`HWAL` 加 2 字节版本号。文件名是 `wal-` 加 20 位十进制起始 LSN 加 `.log`。新段用 `"wbx"` 独占创建，文件已存在则失败。 | 数据库设计 |
| H-DB-18 | 载荷编码：类型标签加长度前缀 | `src/core/wal_codec.cppm:17`–`24`、`53`–`64`；`src/core/wal_codec_impl.cpp:24`–`27`、`64`–`97` | 七种记录类型。每个字段值先写 1 字节类别标签（0 到 4），字符串与数组前面带 4 字节长度。 | 数据库设计 |
| H-DB-19 | 整条记录先在内存编码，再一次写出 | `src/storage/file_wal_impl.cpp:465`–`474` | 注释原文是“整条记录先编码到内存，再一次写入，失败时不会只写出记录头”。 | 数据库设计 |
| H-DB-20 | 持久化保证：先落盘再生效 | `src/core/engine_impl.cpp:160`–`165`、`271`–`277`；`src/storage/file_wal_impl.cpp:238`–`239` | 每次写操作在 `Append` 之后立即 `SyncUpTo`。`FullSync` 先 `fflush` 再 `fcntl(F_FULLFSYNC)`。之后才修改内存并对查询可见。 | 数据库设计 |
| H-DB-21 | 撕裂尾的识别与截断 | `src/storage/file_wal_impl.cpp:120`–`183`、`398`–`402` | 只有最后一个段允许尾部不完整。启动时把最后一个段截断到最后一条完整记录处，并记一条警告日志。中间段出现任何不完整都按数据损坏处理。 | 数据库设计 |
| H-DB-22 | LSN 连续性检查 | `src/storage/file_wal_impl.cpp:196`–`208` | 相邻段之间、段内相邻记录之间 LSN 必须连续，出现断档返回 `DataLoss`。 | 数据库设计 |
| H-DB-23 | 按大小切段 | `src/storage/storage.cppm:57`；`src/storage/file_wal_impl.cpp:462`–`464`、`537` | 默认每段 64 MiB。写入前判断加上本条记录是否超限，超限则轮换到新段。 | 数据库设计 |
| H-DB-24 | 旧格式兼容 | `src/storage/file_wal_impl.cpp:46`、`408`–`409`；`tests/storage/file_wal_test.cpp:346` | 版本 1 的段没有 CRC，只读不写。启动后新记录写进版本 2 的新段。 | 数据库设计 |
| H-DB-25 | 快照文件的布局与校验 | `src/storage/file_wal_impl.cpp:52`、`246`–`324` | 6 字节头 `HSNP` 加版本、8 字节 LSN、内容、末尾 4 字节 CRC32C。写入时边写边累计 CRC，读取时用 `mmap` 映射整个文件后校验。 | 数据库设计 |
| H-DB-26 | 快照的原子发布顺序 | `src/storage/file_wal_impl.cpp:552`–`583`；`tests/storage/file_wal_test.cpp:398` | 依次是：写临时文件并同步、轮换日志段、`rename` 覆盖正式文件、同步目录、删除已被快照覆盖的旧段、再次同步目录。任何一步崩溃都不会同时丢失快照与日志。 | 数据库设计 |
| H-DB-27 | 快照内容与创建流程 | `src/core/snapshot_impl.cpp:22`–`33`、`35`、`62` | `Engine::CreateSnapshot` 持写锁，把目录、每张表的 Schema、各列数据、墓碑位图写入快照，然后对墓碑比例高的图索引做重建。索引本身不进快照。 | 数据库设计 |
| H-DB-28 | 崩溃恢复流程 | `src/core/engine_impl.cpp:106`–`116`、`118`–`151`；`src/core/snapshot_impl.cpp:47`、`79`–`103` | 先 `LoadSnapshot` 得到基准 LSN，再 `Replay` 重放其后的日志。加载表时用存活行重建主键映射与索引。回放走与在线写入相同的 `Do*` 函数，只是不再写日志。 | 数据库设计 |
| H-DB-29 | 独占数据目录 | `src/core/engine_impl.cpp:34`–`35`、`76`–`84` | 目录结构是 `<data_dir>/LOCK` 与 `<data_dir>/wal/`。 | 数据库设计 |
| H-DB-30 | 位图与列的序列化格式 | `src/common/bitmap_impl.cpp:94`–`102`；`src/common/concurrent_bitmap_impl.cpp:77`–`96`；`src/core/column_store_impl.cpp:101`–`114` | 都通过 `ByteWriter` 与 `ByteReader` 读写，先写元素个数再写内容，加载时核对个数与容量。 | 数据库设计 |

### 14.4 距离与向量化

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-DB-31 | 三种度量统一成“越小越好” | `src/common/types.cppm:19`；`src/distance/metric_impl.cpp:15`–`19`、`40`–`67` | L2 用平方距离，不开方。内积取负。余弦在写入与查询时都先归一化，之后按负内积计算。 | 向量检索 |
| H-DB-32 | 用函数指针在运行时选择实现 | `src/distance/distance.cppm:12`–`32`；`src/distance/metric_impl.cpp:43`–`48` | `DistanceKernel` 有 `kScalar`、`kAutoVec`、`kNeon` 三种，`GetDistanceFn` 返回对应的函数指针，默认是 NEON。 | 向量检索 |
| H-DB-33 | 手写 NEON 距离函数 | `src/distance/metric_neon_impl.cpp:13`–`40` | 每次处理 4 个浮点数；用 4 个独立累加器把循环展开成每轮 16 个元素；然后是每轮 4 个的循环；最后用标量处理剩余元素。乘加使用 `vfmaq_f32`。 | 向量检索 |
| H-DB-34 | 自动向量化及其前提 | `src/distance/metric_autovec_impl.cpp:9`–`20`；`bench/results/c1-simd-distance.md:89`–`91` | 普通循环加上允许浮点重结合的编译指示后，编译器生成的代码与手写 NEON 速度相当。默认情况下编译器不敢改变浮点加法顺序。 | 向量检索 |
| H-DB-35 | int8 标量量化 | `src/distance/metric_impl.cpp:69`–`97`；`src/distance/metric_neon_impl.cpp:65`–`72` | 每个向量按自己的最大绝对值缩放到负 127 至 127，保存缩放系数与范数。距离由整数点积加上这两个参数还原。点积用 `vdotq_s32` 一次处理 16 个字节。 | 向量检索 |
| H-DB-36 | 用双精度累加避免溢出与精度损失 | `src/distance/metric_impl.cpp:101`–`107`；`src/index/inverted_impl.cpp:61`、`103` | 归一化与倒排打分都用 `double` 累加。 | 向量检索 |

### 14.5 索引与查询

| 编号 | 知识点 | 证据位置 | 代码片段或说明 | 领域 |
| --- | --- | --- | --- | --- |
| H-DB-37 | 索引不存向量，通过访问器读列存 | `src/common/types.cppm:53`–`75`；`src/index/api.cppm:23`–`59` | `VectorIndex` 只有 `Add(row_id)`、`Search`、`Size`、`MemoryBytes`。向量本体归 `DenseColumn` 所有。 | 向量检索 |
| H-DB-38 | 工厂函数按配置创建索引 | `src/index/index_factory_impl.cpp:15`–`24` | 根据枚举创建 `HnswIndex` 或 `FlatIndex`，`InvertedIndex` 或 `FlatSparseIndex`。 | 向量检索 |
| H-DB-39 | Flat 索引：暴力扫描 | `src/index/flat_index_impl.cpp:38`–`53` | 遍历全部可见行，计算距离，放进 Top-K。结果精确，用作其他索引的正确性基准。 | 向量检索 |
| H-DB-40 | Top-K：用最大堆保留最好的 k 条 | `src/index/top_k.cppm:19`–`39` | 堆顶是当前保留的最差一条。新候选比堆顶好才替换。最后 `sort_heap` 得到从好到差的顺序。`Admits` 用来提前判断一个距离有没有机会进入结果。 | 向量检索 |
| H-DB-41 | 排序的确定性 | `src/common/types_impl.cpp`（`HitLess`）；`src/index/top_k.cppm:15`–`17` | 距离相同时按行号比较，保证每次运行结果一致。NaN 被换成正无穷排在最后。 | 向量检索 |
| H-DB-42 | HNSW 的存储结构 | `src/index/hnsw/hnsw.cppm:80`–`84`；`src/index/hnsw/hnsw_impl.cpp:59`–`67` | 第 0 层邻接表存在一个连续数组 `links0_` 里，每个节点占固定槽位，首槽是度数。上层用 `vector<vector<RowId>>`。第 0 层最多 2M 个邻居，其他层最多 M 个。 | 向量检索 |
| H-DB-43 | 节点层数的确定性随机 | `src/index/hnsw/hnsw_impl.cpp:25`–`44` | 层数由种子与行号经 SplitMix64 哈希得到的均匀数 u 计算，公式是负的 ln(u) 乘以 1/ln(M)，上限 16。因此层数与插入顺序无关（测试 `LevelsIndependentOfInsertionOrder`）。 | 向量检索 |
| H-DB-44 | 单层搜索 | `src/index/hnsw/hnsw_impl.cpp:94`–`125` | 一个按距离从近到远弹出的候选队列，加一个容量为 ef 的结果集。候选队列里最近的点比结果集里最差的点还远时停止。 | 向量检索 |
| H-DB-45 | 用轮次号实现的访问标记 | `src/index/hnsw/hnsw_impl.cpp:47`–`57` | 每次搜索把 16 位轮次号加一，某个节点的标记等于当前轮次号就表示已访问，不需要每次清空数组。轮次号回绕到 0 时整体清零。 | 向量检索 |
| H-DB-46 | 启发式选邻居 | `src/index/hnsw/hnsw_impl.cpp:128`–`133`、`143` | 候选只有在比所有已选邻居离新节点更近时才被选中，使邻居方向分散。反向连边超过度数上限时重新选一遍。 | 向量检索 |
| H-DB-47 | 插入与查询的整体流程 | `src/index/hnsw/hnsw_impl.cpp:227`–`274`、`276`–`309` | 从入口点出发，在高层以宽度 1 贪心下降，到目标层后以宽度 ef 搜索。查询的 ef 取 `ef_search` 与所需候选数的较大者。 | 向量检索 |
| H-DB-48 | 带过滤的图搜索 | `src/index/hnsw/hnsw_impl.cpp:101`–`109`、`284`；`tests/index/hnsw_index_test.cpp:236` | 不可见的节点仍然参与导航，只是不进入结果集。可见行少于 ef 时直接对这些行做精确计算，不走图。 | 向量检索 |
| H-DB-49 | 离线并行建图 | `src/index/hnsw/hnsw_impl.cpp:188`–`225` | 第一个节点单独插入，其余节点由多个线程并行连接。 | 向量检索 |
| H-DB-50 | 图中已删除节点的清理 | `src/index/hnsw/hnsw_impl.cpp:330`–`352`；`src/core/snapshot_impl.cpp:105`–`116` | 被标记删除的节点超过总数的 20% 时，用存活行重建一张新图并替换旧图。触发时机是创建快照。 | 向量检索 |
| H-DB-51 | 量化粗排加精确重排 | `src/index/hnsw/int8.cppm:33`–`57`；`src/index/hnsw/hnsw_impl.cpp:281`、`305`–`308` | 先用 int8 距离取出较多候选（默认是 top_k 的两倍），再用原始浮点向量重新计算距离并取前 top_k 个。 | 向量检索 |
| H-DB-52 | 稀疏向量与内积 | `src/common/types.cppm:41`–`47`；`src/index/flat_sparse_index_impl.cpp:20`–`25` | 稀疏向量是下标数组与取值数组，下标严格递增。两个稀疏向量的内积用双指针归并计算。没有共同下标时返回空值，该行不进入结果。 | 向量检索 |
| H-DB-53 | 倒排索引 | `src/index/inverted.cppm:26`–`42`；`src/index/inverted_impl.cpp:22`–`35` | 每个词下标对应一条倒排表，表内按行号有序，同时记录该表的权重上下界。 | 向量检索 |
| H-DB-54 | 逐项累加算法 | `src/index/inverted_impl.cpp:60`–`61` | 依次遍历查询里每个词的倒排表，把贡献累加到哈希表里，最后取 Top-K。 | 向量检索 |
| H-DB-55 | WAND 上界剪枝算法 | `src/index/inverted_impl.cpp:81`–`146` | 每条倒排表有一个游标与一个贡献上界。游标按当前行号排序后，累加上界直到有可能进入 Top-K，那个位置的行号称为枢轴。枢轴之前的行不可能入选，用二分直接跳过。浮点误差通过一个略大于 1 的余量系数处理。 | 向量检索 |
| H-DB-56 | 标量过滤 | `src/core/api.cppm:88`–`98`；`src/core/filter_impl.cpp:54`–`134` | 条件之间是“并且”关系。运算符有等于、不等、四种大小比较、属于集合。实现方式是从全 1 位图开始，对每个条件逐行检查并清掉不满足的位。 | 数据库设计 |
| H-DB-57 | 一次查询的完整流程 | `src/core/table_impl.cpp:543`–`618` | 读取已发布行数、校验参数、准备各路查询、求过滤位图、构造行过滤器、各路分别检索、单路直接取结果或多路融合、按行号取回主键与输出列。 | 数据库设计 |
| H-DB-58 | 多路召回与倒数排名融合 | `src/core/fusion_impl.cpp:21`–`44`；`src/core/table_impl.cpp:205`–`210` | 每一路贡献 `1.0 / (rrf_k + rank)`，按行号累加后取前 top_k 个。最多 8 路，`top_k` 最大 1024，每路候选上限 10000。 | 向量检索 |
| H-DB-59 | 分数种类 | `src/core/api.cppm:136`；`proto/hector/v1/hector.proto:123` | 结果里标明分数是 L2 距离、内积还是融合分数，调用者据此判断越大越好还是越小越好。 | 数据库设计 |
| H-DB-60 | 统计信息 | `src/core/api.cppm:150`–`159`；`src/core/table_impl.cpp:620` | 存活行数、已删除行数、每列的已索引行数与内存占用、最新 LSN。 | 数据库设计 |
| H-DB-61 | 客户端侧的 BM25 编码 | `clients/python/hector_client/bm25.py:35`–`68` | 服务端只计算稀疏内积。BM25 的权重在客户端算好后作为稀疏向量写入，查询向量对每个已知词取权重 1。 | 向量检索 |

---

## 15. 两条完整调用链

### 15.1 调用链 A：一次 Insert 从 gRPC 入口到 WAL 落盘再到对查询可见

| 跳 | 文件与函数 | 行号 | 这一跳初学者需要懂的语法与概念 |
| ---: | --- | --- | --- |
| 1 | 生成代码里的 `HectorService::Service` 把请求分发到虚函数 | 构建目录，不在仓库 | 虚函数与动态分发。gRPC 的线程在这里调用我们重写的方法。 |
| 2 | `src/server/hector_service.cpp`，`HectorServiceImpl::Insert` | 91–100 | 重写基类虚函数；未命名参数；指针参数用 `->` 访问；立即调用的 lambda；两个错误处理宏。 |
| 3 | `src/server/proto_convert.cpp`，`RowsFromProto`，内部调用 `ValueFromProto` | 353、168 | `RepeatedPtrField` 的遍历；`oneof` 的 `kind_case()`；`std::variant` 的构造；带路径的错误信息。 |
| 4 | `src/core/engine_impl.cpp`，`Engine::Insert` | 358–361 | 按值接收 `vector` 再 `std::move`；`std::lock_guard` 加写锁；检查失败态。 |
| 5 | `src/core/engine_impl.cpp`，`Engine::DoWriteRows` | 262–278 | `StatusOr` 的链式传递；`replay_lsn` 为 0 表示在线写入。 |
| 6 | `src/core/engine_impl.cpp`，`Engine::FindTable` | 172–173 | 读写锁的读锁；`std::map` 用 `string_view` 做异构查找；返回 `shared_ptr<Table>`。 |
| 7 | `src/core/table_impl.cpp`，`Table::PrepareInsert`，内部调用 `ValidateFields` | 362–398、158 | `const` 成员函数不改状态；`flat_hash_set<string_view>` 查批内重复；`std::get_if`；余弦向量归一化；稀疏向量排序。 |
| 8 | `src/core/wal_codec_impl.cpp`，`EncodeRows`，内部调用 `WriteValue` | 157、64 | 把结构化数据写成字节序列；类型标签；长度前缀；小端序。 |
| 9 | `src/core/engine_impl.cpp`，`Engine::LogOnline` | 160–165 | 先追加后同步；同步失败进入失败态。 |
| 10 | `src/storage/file_wal_impl.cpp`，`FileWal::Append` | 453–476 | 通过基类指针调用派生类实现；互斥锁；原子变量的 `relaxed` 读与 `release` 写；CRC 校验；必要时轮换段。 |
| 11 | `src/storage/file_wal_impl.cpp`，`FileWal::WriteLocked` | 423–427 | `std::fwrite` 的返回值检查；可注入的写函数；数据此时还在用户态缓冲区。 |
| 12 | `src/storage/file_wal_impl.cpp`，`FileWal::SyncUpTo`、`SyncLocked`、`SyncCurrentLocked` | 478、486、494 | 名字以 `Locked` 结尾的函数要求调用者已持锁；已同步的位置直接返回。 |
| 13 | `src/storage/file_wal_impl.cpp`，`FullSync` | 238–239 | `fflush` 把用户态缓冲交给内核；`fcntl(F_FULLFSYNC)` 要求磁盘真正写入。到这一步记录才算持久。 |
| 14 | `src/core/table_impl.cpp`，`Table::ApplyInsert`，内部调用 `IndexRow` | 410–437、400–405 | 向列存追加；通过虚函数调用 `HnswIndex::Add` 或 `FlatIndex::Add`；持写锁更新主键映射；`insert_or_assign`。 |
| 15 | `src/core/table_impl.cpp`，`Table::Publish` | 462–464 | 先设置墓碑，再 `fetch_add(..., std::memory_order_release)`。从这一刻起新行对查询可见。 |
| 16 | 回到 `HectorServiceImpl::Insert` 填写响应，再经 `Finish` 与 `ToGrpcStatus` 返回 | `hector_service.cpp:95`–`96`、`24`；`status_convert.cpp:7` | protobuf 的 `set_x`；状态码转换。 |

这条链体现了全项目最重要的一条顺序约束：校验、写日志、同步、改内存、发布，这五步的先后不能调换。

### 15.2 调用链 B：一次 Search 从 gRPC 入口到返回 Top-K

| 跳 | 文件与函数 | 行号 | 这一跳初学者需要懂的语法与概念 |
| ---: | --- | --- | --- |
| 1 | `src/server/hector_service.cpp`，`HectorServiceImpl::Search` | 142–151 | 与 Insert 相同的 lambda 加宏的结构。查询不拿写锁。 |
| 2 | `src/core/engine_impl.cpp`，`Engine::GetTable` | 351 | 返回 `shared_ptr<const Table>`，持有期间表不会被销毁。 |
| 3 | `src/server/proto_convert.cpp`，`SearchRequestFromProto`，内部调用 `RouteFromProto`、`ConditionFromProto`、`FusionFromProto` | 375、262、282、294 | 把请求转成内部的 `SearchRequest`；`variant<vector<float>, SparseVector>` 表示稠密或稀疏查询。 |
| 4 | `src/core/table_impl.cpp`，`Table::Search` 开头 | 543–553 | `load(std::memory_order_acquire)` 读取已发布行数，作为本次查询的一致性边界；参数范围校验。 |
| 5 | `src/core/table_impl.cpp`，`PrepareRoute` 与 `ResolveSearchOutputColumns` | 260、308 | 按列名找列；核对查询类型与列类型；对余弦查询向量做归一化；排序去重。 |
| 6 | `src/core/filter_impl.cpp`，`EvaluateFilter` | 96–134 | `std::visit` 比较两个 `variant`；函数模板 `CompareTyped`；位图清位。 |
| 7 | `src/core/table_impl.cpp`，构造 `RowFilter` | 566 | 裸指针表示可选的限制；`optional` 转可空指针。 |
| 8 | `src/core/table_impl.cpp`，读锁内复制索引指针 | 570 | `std::shared_lock`；复制 `shared_ptr` 后放锁。 |
| 9a | `src/index/hnsw/hnsw_impl.cpp`，`HnswIndex::Search` | 276–309 | 虚函数分发；`thread_local`；泛型 lambda；可见行很少时退化为精确计算。 |
| 9b | `src/index/hnsw/hnsw_impl.cpp`，`HnswIndex::SearchLayer` | 94–125 | 成员函数模板；`std::priority_queue` 加自定义比较器；`TopK`；`std::move(best).Take()`。 |
| 9c | `src/index/hnsw/hnsw_impl.cpp`，`HnswIndex::Score`，再到 `src/distance/metric_neon_impl.cpp` 的 `L2SquaredNeon` | 90；22–40 | 通过函数指针调用；NEON 内建函数；循环展开。 |
| 9d | 开启量化时：`src/index/hnsw/int8.cppm` 的 `Scorer` 与 `Rerank` | 33–38、52–57 | 返回闭包；初始化捕获；`std::partial_sort`。 |
| 9e | 其他索引路径：`FlatIndex::Search`；`InvertedIndex::Search` 再到 `Wand` 或 `TermAtATime` | `flat_index_impl.cpp:38`；`inverted_impl.cpp:55`、`81`、`60` | 暴力扫描；倒排表游标；`std::span` 的 `subspan`；`std::lower_bound`。 |
| 10 | `src/core/fusion_impl.cpp`，`Fuse`（多路时） | 21–44 | 哈希表累加；倒数排名公式；`std::partial_sort`。 |
| 11 | `src/core/table_impl.cpp`，`Table::Search` 结尾，内部调用 `ReadValue` | 592–618、470 | 按行号取主键与输出列；确定分数种类。 |
| 12 | `src/server/proto_convert.cpp`，`SearchResultToProto` | 394 | `mutable_x()`、`add_x()`；`std::visit` 加函数对象写回 `oneof`。 |
| 13 | `src/server/hector_service.cpp`，`Finish` | 24 | 状态转换与失败日志。 |

这条链的要点是读路径全程不拿全局写锁，一致性靠第 4 跳读到的已发布行数与第 7 跳的行过滤器保证。

---

## 16. 任务说明举例但源码中没有出现的内容

以下各项我用 `grep` 在 `src`、`tests`、`bench` 中检索过，结果为零。学习项目如果讲了这些内容，它们不属于“读懂 Hector 所必需”。

| 内容 | 检索结果 |
| --- | --- |
| AVX 或其他 x86 向量指令 | 没有 `immintrin.h`，也没有 `__AVX` 条件编译。只有 ARM NEON。 |
| 线程池 | 没有。并行建图是临时创建 `std::thread` 再 `join`。 |
| vcpkg、Conan、独立工具链文件 | 没有。 |
| 概念与 `requires` 子句 | 没有。`requires` 只作为英文单词出现在错误信息字符串里。 |
| 协程、`std::ranges`、`std::format`、`std::jthread` | 没有。日志格式化由 spdlog 完成。 |
| 可变参数模板、模板特化、`std::forward` | 没有。 |
| 定位 `new`、`const_cast`、`goto`、`friend`、`noexcept` | 没有。 |
| 自定义运算符重载 | 只有 `operator()` 与被删除的 `operator=`。没有重载比较或算术运算符。 |
| `std::weak_ptr`、`enable_shared_from_this`、`std::scoped_lock`、`compare_exchange`、`std::call_once` | 没有。 |
| `std::condition_variable` | 只在 `tests/index/hnsw_index_test.cpp:273` 出现，`src` 里没有。 |
| 作为数据分片的 Segment | 没有。源码里的段只指 WAL 的日志段文件。表数据是内存里的分块列存，没有落盘的数据段，也没有合并压实。 |
| 多重继承、虚继承 | 没有。 |
| IVF、乘积量化、磁盘索引 | 没有。量化只有 int8 标量量化。 |

---

## 17. 理解 Hector 必需、但源码没有直接讲解的前置知识

| 编号 | 前置知识 | 哪段代码需要它 |
| --- | --- | --- |
| H-PRE-01 | 二进制、十六进制与位运算的含义 | `src/common/bitmap_impl.cpp:27`–`89` 的掩码与移位；`src/storage/file_wal_impl.cpp:47` 的魔数；`src/index/hnsw/hnsw_impl.cpp:26` 的哈希常量。 |
| H-PRE-02 | 字节序，特别是小端序 | `src/common/byte_stream_impl.cpp:24`–`32` 按 `value >> (8 * i)` 逐字节写出；`tests/storage/byte_io_test.cpp:52`；`bench/eval_io_impl.cpp:27` 直接把文件字节读进 `int32_t`，隐含假设本机是小端。 |
| H-PRE-03 | 补码与有符号、无符号整数的转换 | `src/core/column_store_impl.cpp:245` 把 `int64_t` 按位当作 `uint64_t` 保存；`src/index/hnsw/hnsw_impl.cpp:174`、`198`、`228` 中 `int8_t` 层号先转 `uint8_t` 再变宽，避免符号扩展。 |
| H-PRE-04 | IEEE 754 浮点数：NaN、无穷、负零、有效位数、舍入 | `src/index/top_k.cppm:15`–`17`；`src/core/table_impl.cpp:47`；`tests/core/wal_codec_test.cpp:69`–`75` 逐位比较负零；`src/index/hnsw/hnsw_impl.cpp:42`–`43` 取 53 位构造均匀数；`tests/distance/distance_kernel_test.cpp:90` 的误差上界。 |
| H-PRE-05 | 浮点加法不满足结合律，融合乘加会改变结果 | `src/distance/metric_autovec_impl.cpp:10`；`CMakeLists.txt:30` 的 `-ffp-contract=on`；三种距离实现的结果只能在误差范围内相等。 |
| H-PRE-06 | SIMD 的基本概念：向量寄存器、通道、对齐与非对齐加载、循环展开与多累加器 | `src/distance/metric_neon_impl.cpp:22`–`40`；`tests/distance/distance_kernel_test.cpp:142`–`149`。 |
| H-PRE-07 | 校验和与 CRC32C | `src/storage/file_wal_impl.cpp:55`、`254`、`312`。需要知道它能发现位翻转与截断，但不能防篡改。 |
| H-PRE-08 | 文件写入的三层缓冲：用户态缓冲、内核页缓存、磁盘自身缓存 | `src/storage/file_wal_impl.cpp:238`–`239`。`fwrite` 只写到第一层，`fflush` 推到第二层，`F_FULLFSYNC` 才要求磁盘落盘。在 macOS 上普通 `fsync` 不保证最后一步。 |
| H-PRE-09 | 目录也需要同步，重命名是原子操作 | `src/storage/file_wal_impl.cpp:228`–`233`、`568`–`573`。新建、删除、重命名文件改的是目录项。 |
| H-PRE-10 | 崩溃时可能只写了一部分（撕裂写） | `src/storage/file_wal_impl.cpp:120`–`183`。 |
| H-PRE-11 | 文件描述符、`errno` 与打开标志 | `src/core/engine_impl.cpp:77`–`92`；`src/storage/file_wal_impl.cpp:220`–`233`。 |
| H-PRE-12 | 虚拟内存与内存映射文件 | `src/storage/file_wal_impl.cpp:302`–`307`。 |
| H-PRE-13 | 文件锁与进程互斥 | `src/core/engine_impl.cpp:81`。 |
| H-PRE-14 | POSIX 信号、信号屏蔽字、信号在多线程进程里的投递规则 | `src/server/main.cpp:58`–`92`。 |
| H-PRE-15 | 进程创建、管道、退出码 | `tests/server/hectord_cli_test.cpp:45`–`142`；`clients/python/tests/conftest.py` 的文档字符串解释了为什么不能把日志接到管道上。 |
| H-PRE-16 | C++ 内存模型：数据竞争、先行发生关系、`acquire` 与 `release` 的配对 | `src/core/column_store_impl.cpp:87`–`94`；`src/common/concurrent_bitmap_impl.cpp:43`–`69`；`src/core/table_impl.cpp:464`、`545`。 |
| H-PRE-17 | 读写锁的语义、锁的粒度、锁的获取顺序 | `src/core/core.cppm:128`–`144`；`src/index/hnsw/hnsw_impl.cpp:232`–`269`。 |
| H-PRE-18 | 预写日志、日志序列号、检查点、崩溃恢复、幂等回放的数据库理论 | `src/storage/storage.cppm:31`–`48`；`src/core/engine_impl.cpp:106`–`151`。源码只有实现，没有解释为什么“先写日志”能保证持久性。 |
| H-PRE-19 | 追加式存储与逻辑删除的取舍 | `src/core/columns.cppm`；`src/core/table.cppm:112`。 |
| H-PRE-20 | 数据结构基础：二叉堆、哈希表、有序映射、二分查找、广度优先搜索、双指针归并 | `src/index/top_k.cppm`；`src/index/inverted_impl.cpp:34`；`src/index/hnsw/hnsw_impl.cpp:357`–`379`；`src/index/flat_sparse_index_impl.cpp:25`。 |
| H-PRE-21 | 严格弱序 | `src/index/top_k.cppm:15` 的注释直接使用了这个术语。 |
| H-PRE-22 | 向量检索基础：L2 距离、内积、余弦相似度与归一化的关系 | `src/distance/metric_impl.cpp:40`–`67`、`101`。 |
| H-PRE-23 | 近似最近邻、召回率、精度与速度的权衡 | `tests/index/hnsw_index_test.cpp:197`；`bench/hector_eval.cpp:240`。 |
| H-PRE-24 | HNSW 论文：分层图、指数分布的层数、M 与 ef 参数、启发式选邻 | `src/index/hnsw/hnsw_impl.cpp:41`–`44`、`128`–`133`。 |
| H-PRE-25 | 标量量化的原理与误差来源 | `src/distance/metric_impl.cpp:69`–`97`。 |
| H-PRE-26 | 信息检索基础：倒排索引、词频与逆文档频率、BM25、WAND 的上界思想、倒数排名融合、nDCG | `src/index/inverted_impl.cpp:81`–`146`；`clients/python/hector_client/bm25.py`；`src/core/fusion_impl.cpp:27`；`bench/hybrid/evaluate.py:84`。 |
| H-PRE-27 | Protocol Buffers 的字段编号、默认值语义与变长整数编码 | `proto/hector/v1/hector.proto`；`clients/python/hector_client/client.py:21`–`26`、`166`–`167` 手算了序列化长度。 |
| H-PRE-28 | gRPC 的一元调用模型、状态码、通道、消息大小上限 | `src/server/hector_service.cpp`；`tests/server/service_integration_test.cpp:191`–`194`。 |
| H-PRE-29 | C++ 编译模型：翻译单元、声明与定义、链接、单一定义规则 | `cmake/HectorSanitizers.cmake:22`–`28` 的注释；`src/index/index.cppm:18` 的不完整类型。 |
| H-PRE-30 | 模块的编译产物与依赖扫描 | `CMakeLists.txt:1`；`CMakePresets.json:12`。模块接口要先编译，所以构建系统必须先扫描依赖。 |
| H-PRE-31 | 消毒器的工作原理与运行时选项 | `CMakePresets.json:75`–`76`；`src/server/main.cpp:36`–`41`。 |
| H-PRE-32 | 正则表达式 | `tests/build/CMakeLists.txt:7`–`8`、`85`；`src/core/schema_impl.cpp:44` 的名字规则是手写的字符判断。 |
| H-PRE-33 | 基准测试方法：预热、重复、中位数、百分位延迟、系统负载的影响 | `bench/results/c1-simd-distance.md:16`–`20`、`93`–`95`；`bench/hector_eval.cpp:255`–`286`。 |
| H-PRE-34 | Homebrew、Ninja、Git 的基本使用 | `README.md`；`cmake/HectorDeps.cmake:9`。 |

---

## 18. 开发者需要掌握的生成机制与无需逐行学习的机器生成代码

### 18.1 需要掌握的生成机制

| 机制 | 需要掌握到什么程度 | 证据位置 |
| --- | --- | --- |
| `.proto` 文件的语法 | 能读懂并修改 `service`、`rpc`、`message`、`enum`、`oneof`、`map`、`repeated`、`optional`，知道字段编号不能随意改。 | `proto/hector/v1/hector.proto` |
| CMake 里的生成步骤 | 知道四个生成文件是怎么来的、放在哪里、为什么改了 proto 会自动重新生成。 | `proto/CMakeLists.txt:13`–`29` |
| 生成类的使用方式 | 读字段 `x()`；写字段 `set_x()`；取可修改的子消息 `mutable_x()`；追加元素 `add_x()`；`oneof` 的 `kind_case()` 与 `kXxx` 常量；`has_x()`；`RepeatedPtrField` 与 `Map` 的遍历。 | `src/server/proto_convert.cpp:132`–`204` |
| 生成的服务基类与客户端存根 | 继承 `HectorService::Service` 并重写方法；测试里用 `HectorService::NewStub(channel)` 发请求。 | `src/server/hector_service.h:23`；`tests/server/service_integration_test.cpp:182` |
| 改接口时要同步修改的位置 | proto 文件、`hector_service.h` 与 `.cpp`、`proto_convert`、`proto_smoke_test.cpp` 的静态断言、Python 客户端。 | `tests/build/proto_smoke_test.cpp:21`–`33` |
| Python 存根的生成 | 知道要先运行脚本，否则导入时报错并提示。 | `clients/python/scripts/gen_proto.sh`；`clients/python/hector_client/__init__.py:14`–`19` |
| 测试用例的自动发现 | 知道新增 `TEST` 后不需要手工登记。 | `tests/CMakeLists.txt:21`–`22` |
| 每个源文件对应一个静态检查目标 | 知道新增文件会被 `GLOB_RECURSE` 自动纳入格式与静态检查。 | `cmake/HectorTooling.cmake:17`–`43` |

### 18.2 无需逐行学习的机器生成内容

| 内容 | 位置 | 说明 |
| --- | --- | --- |
| `hector.pb.h`、`hector.pb.cc`、`hector.grpc.pb.h`、`hector.grpc.pb.cc` | 构建目录 `build/<预设>/proto/gen/hector/v1/` | 由 `protoc` 生成，不入库。只需要会用它们的公开接口。 |
| `hector_pb2.py`、`hector_pb2_grpc.py` | `clients/python/hector_client/_gen/` | 由 `grpc_tools.protoc` 生成，不入库。 |
| `compile_commands.json`、`build.ninja`、模块的二进制接口文件 | 构建目录 | 由 CMake 与编译器生成。 |
| 第三方源码 | 构建目录 `_deps/` | FetchContent 下载的 GoogleTest、Google Benchmark、spdlog。 |
| 基准结果 JSON | `bench/results/*.json` | Google Benchmark 的输出。只需要知道有 `context` 与 `benchmarks` 两部分，以及 `aggregate_name`、`cpu_time`、`real_time`、`time_unit` 这几个字段的含义。 |
| 宏 `TEST`、`ABSL_FLAG`、`BENCHMARK` 展开后的代码 | 第三方头文件 | 只需要知道它们各自定义了什么名字、怎么使用，不需要阅读展开结果。 |

---

## 19. 知识点数量汇总

| 领域 | 编号前缀 | 条数 |
| --- | --- | ---: |
| 基础语法与细小语法 | H-SYN | 35 |
| 类设计 | H-CLS | 21 |
| 指针、内存与生命周期 | H-MEM | 22 |
| 标准库 | H-STL | 30 |
| 模板与现代 C++ 特性 | H-TPL | 16 |
| C++20 模块 | H-MOD | 10 |
| 预处理与宏 | H-MAC | 17 |
| 错误处理 | H-ERR | 15 |
| 并发 | H-CON | 19 |
| 编译与工程组织 | H-BLD | 13 |
| CMake | H-CMK | 49 |
| 第三方依赖 | H-DEP | 13 |
| 测试与基准 | H-TST | 24 |
| 数据库与向量检索设计 | H-DB | 61 |
| 前置知识 | H-PRE | 34 |
| 合计 | | 379 |

很多条目把同一主题下的几种具体写法合并在一行里。如果按最细粒度拆开，条数会多出一倍左右。做覆盖矩阵时建议以编号为单位判断“是否覆盖”，再在备注里记录该条目下漏掉的具体写法。
