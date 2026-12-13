# Hector 源码导读：跟着一次写入和一次查询走到底

[回到导读入口](README.md)

Hector 是一个用 C++20 写的向量数据库，核心源码只有几十个文件，很适合作为你读的第一个真实工程。这一篇不按目录逐个介绍文件，而是带你跟着两个请求从头走到尾：一次写入（Insert）和一次查询（Search）。每走一步，都先贴出真实的源码，再说明其中每个写法对应课程里的哪个小示例。

## 读之前

### 需要先学完哪些章

| 你要读的部分 | 需要先学完 |
| --- | --- |
| 第 1 节，三个点的例子 | 第 2 章 |
| 第 3 节，写入链 | 第 2 到 6 章；第 8 章的互斥锁和原子变量 |
| 第 4 节，查询链 | 第 2 到 6 章；第 8 章的读写锁 |
| 第 5 节，日志尾部 | 第 9 章的预写日志 |
| 第 6 节，线程与锁总表 | 第 8 章 |

没学到的部分先跳过，不影响读前面的小节。

### 怎样拿到同一份代码

Hector 的代码每天都在变。为了让讲义里的行号和你看到的一致，这一篇固定使用 `feature/c5-persistence-next` 分支上的一次提交，提交号是 `1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287`。下文所有的文件路径都从 Hector 仓库的根目录算起，所有行号都以这次提交为准。

仓库地址是 `https://github.com/Harry-Hz-Zhang/Hector`。这个仓库是否对你开放，取决于你有没有访问权限，我没有验证过它是不是公开仓库。打不开也不要紧：下面要读的每一段代码都已经抄在讲义里了。

如果你的电脑上已经有 Hector 仓库，不需要切换分支就能读到这次提交里的文件。先进入你自己存放 Hector 的目录，再执行下面的命令。

```bash
cd 你存放Hector仓库的目录
rev=1e2c714fbd2ebcbd4aefda6fa82568bb6f9c2287
git show "${rev}:src/core/table_impl.cpp" | nl -ba | sed -n '543,566p'
```

第二行把提交号存进变量 `rev`，省得每次重打。第三行分三段：`git show "提交号:文件路径"` 打印那次提交里这个文件的内容，你当前打开的分支不会受任何影响；`nl -ba` 给每一行加上行号；`sed -n '543,566p'` 只显示第 543 到 566 行。想读别的文件，换掉文件路径和行号就行。

想知道一个函数在哪个文件里，用下面的命令在那次提交里搜索。

```bash
git grep -n 'Table::Search' "$rev" -- src
```

## 1. 先用三个点算一遍

读数据库的代码之前，先亲手算一次它要算的东西。`tests/core/table_search_test.cpp` 第 121 到 137 行有一个测试叫 `SingleDenseRouteScoresAndKind`。它往表里放了三个平面上的点，然后问：离查询点 `(0.9, 0)` 最近的两个点是谁？

| 主键 | 坐标 | 横坐标相减再平方 | 预期排名 |
| --- | --- | --- | --- |
| `p0` | (0, 0) | 0.9 × 0.9 = 0.81 | 第 2 名 |
| `p1` | (1, 0) | (−0.1) × (−0.1) = 0.01 | 第 1 名 |
| `p2` | (3, 0) | (−2.1) × (−2.1) = 4.41 | 第 3 名 |

三个点的纵坐标都是 0，所以纵坐标那一项不用算。Hector 在这里返回的是欧氏距离的**平方**，没有开根号。只比较谁更近时，平方和开过根号的顺序是一样的，省掉开根号可以少算一步。

测试里发起查询的两行是这样的：

```cpp
const std::vector<float> query = {0.9F, 0.0F};
auto result = l2->Search(Request(2, {DenseRoute(query)}));
```

第一行创建了一个装单精度小数的动态数组。`F` 后缀表示这个字面量是 `float` 类型。

第二行从括号最里面读。`DenseRoute(query)` 说明这次用哪组数去查。`Request(2, ...)` 把它装进请求，数字 2 表示最多要两条结果。`l2` 是一个指向表的智能指针，`->` 调用表的成员函数 `Search`。

这个测试的第 130 行检查返回顺序，第 135 行把 2 改成了 10。表里只有三行，所以第 137 行期待的结果只有三个名字。

**试一试。** 如果查询点换成 `(0.5, 0)`，`p0` 和 `p1` 的距离平方都是 0.25，谁排第一？答案在 `src/common/types_impl.cpp` 的 `HitLess` 函数里：距离相同时比较内部行号，行号小的在前。`p0` 先写入，行号更小，所以它排第一。

接下来的两条调用链，回答的就是「这三个点是怎样写进去的」和「这个答案是怎样算出来的」。

## 2. 一张地图：代码分成哪几层

| 目录 | 负责什么 | 本篇会读到的文件 |
| --- | --- | --- |
| `src/server` | 接收网络请求，把请求转成内部类型。 | `hector_service.cpp`、`main.cpp` |
| `src/core` | 引擎和表：校验、写入、查询的主流程。 | `engine_impl.cpp`、`table_impl.cpp` |
| `src/storage` | 预写日志和快照，负责把数据写到磁盘。 | `file_wal_impl.cpp` |
| `src/index` | 各种索引。 | `hnsw/hnsw_impl.cpp`、`top_k.cppm` |
| `src/distance` | 计算两个向量的距离。 | 本篇不展开 |
| `src/common` | 各层共用的小工具。 | `status.h` |

文件名有两种后缀。`.cppm` 是 C++20 模块的接口文件，作用相当于头文件，里面是类的声明。`_impl.cpp` 是对应的实现文件，里面是函数体。想知道一个类有哪些成员，看 `.cppm`；想知道一个函数怎样执行，看 `_impl.cpp`。模块在[第 7 章](../07-build/README.md)第 5 节讲。

> 📝 **工程经验**：Hector 规定下层不能依赖上层，例如索引层的代码不能直接调用存储层去写磁盘，并且在构建脚本里（`cmake/HectorLayering.cmake` 的 `hector_check_layering`）自动检查这条规定。这样做的原因是：索引算法只和内存里的数据打交道，就可以脱离磁盘单独测试；哪一层出了问题，要查的范围也只限于它和它下面的几层。

## 3. 调用链 A：一次写入

一次 Insert 要依次经过五件事：**校验、写日志、同步到磁盘、改内存、发布**。这五步的先后顺序不能调换，这是整个工程最重要的一条约束。读下面每一步时，请留意它属于这五件事里的哪一件。

```text
客户端
  │ 网络请求
  ▼
HectorServiceImpl::Insert      第 3.1 步  入口
  ▼
Engine::Insert                 第 3.2 步  加写锁
  ▼
Engine::DoWriteRows            第 3.3 步  总流程：校验、写日志、改内存、发布
  ├─ Table::PrepareInsert                 校验
  ├─ Engine::LogOnline         第 3.4 步  写日志并同步
  │    ├─ FileWal::Append      第 3.5 步  把记录写进文件
  │    └─ FileWal::SyncUpTo    第 3.6 步  要求磁盘真正写入
  ├─ Table::ApplyInsert        第 3.7 步  改内存
  └─ Table::Publish            第 3.8 步  让读者看见
```

**整条链都运行在同一个线程上**：gRPC 框架从自己的线程池里取出一个线程来处理这个请求，下面每一步都是这个线程在执行的普通函数调用。gRPC 是一个网络通信框架，[第 11 章](../11-frameworks/README.md)第 2 节讲。

### 3.1 入口：HectorServiceImpl::Insert

`src/server/hector_service.cpp` 第 91 到 100 行：

```cpp
grpc::Status HectorServiceImpl::Insert(grpc::ServerContext * /*context*/, const v1::InsertRequest *request, v1::InsertResponse *response) {
    const absl::Status status = [&]() -> absl::Status {
        HECTOR_ASSIGN_OR_RETURN(std::vector<RowInput> rows, RowsFromProto(request->rows()));
        HECTOR_ASSIGN_OR_RETURN(WriteResult result, engine_.Insert(request->database(), request->table(), std::move(rows)));
        response->set_inserted(result.affected);
        response->set_lsn(result.lsn);
        return absl::OkStatus();
    }();
    return Finish("Insert", status);
}
```

这一步持有的锁：没有。

这十行做了三件事：把网络请求里的行转成内部的 `RowInput`，交给引擎写入，把结果填进回复。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `HectorServiceImpl::Insert` 重写了框架基类的虚函数，框架通过基类指针调用到这里。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md)的 `interface.cpp` |
| `grpc::ServerContext * /*context*/`：形参只有类型没有名字，表示这个参数用不到。 | 课程没有单独的示例。名字被注释掉是为了不触发「参数未使用」的警告。 |
| `request->rows()`：通过指针调用成员函数。 | [第 3 章第 1 篇](../03-memory/1-address.md)；[第 4 章第 1 篇](../04-classes/1-data.md) |
| `[&]() -> absl::Status { ... }()`：写完立刻调用的 lambda。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `immediate.cpp` |
| `HECTOR_ASSIGN_OR_RETURN(变量, 调用)`：失败就返回错误，成功就把值存进变量。 | [第 6 章第 4 篇](../06-generic/4-errors.md)的 `assign_or_return.cpp` |
| `std::move(rows)`：把整批行转交给引擎，不复制。 | [第 4 章第 2 篇](../04-classes/2-lifetime.md)的 `move.cpp` |

**第一次读容易卡住的地方。** 两个宏里各藏着一个 `return`。那个 `return` 退出的是 lambda，不是外层的 `Insert`。所以不管 lambda 里哪一步失败，最后一行的 `Finish("Insert", status)` 都会执行。`Finish` 在同一个文件的第 24 到 29 行，它在失败时打一条日志，再把内部的状态转换成 gRPC 的状态。

`request` 和 `response` 的类型不是人写的，是工具根据接口描述文件自动生成的，`set_inserted` 这样的函数也是生成的。读这段代码不需要打开生成的文件，知道 `set_某字段(值)` 是在填写回复就够了。

### 3.2 加写锁：Engine::Insert

`src/core/engine_impl.cpp` 第 358 到 362 行：

```cpp
absl::StatusOr<WriteResult> Engine::Insert(std::string_view database, std::string_view table, std::vector<RowInput> rows) {
    std::lock_guard<std::mutex> lock(write_mu_);
    HECTOR_RETURN_IF_ERROR(CheckWritable());
    return DoWriteRows(database, table, std::move(rows), /*upsert=*/false, 0);
}
```

这一步持有的锁：从第二行起持有 `write_mu_`，一直到函数返回。

`write_mu_` 是整个引擎唯一的一把写锁（声明在 `src/core/core.cppm` 第 136 行）。同一时刻只有一个线程能执行写入，所以后面的「写日志、改内存、发布」不会和另一次写入交错。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| 返回类型 `absl::StatusOr<WriteResult>`：要么是结果，要么是错误。 | [第 6 章第 4 篇](../06-generic/4-errors.md)的 `status_or.cpp` |
| `std::string_view`：只借用一段文字，不复制。 | [第 3 章第 4 篇](../03-memory/4-view.md) |
| `std::vector<RowInput> rows` 按值接收，调用方用 `std::move` 交进来。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的 `sink.cpp` |
| `std::lock_guard<std::mutex> lock(write_mu_);`：构造时加锁，离开作用域时自动解锁。 | [第 8 章](../08-concurrency/README.md)的互斥锁一篇 |
| `HECTOR_RETURN_IF_ERROR(调用)`：失败就提前返回。 | [第 6 章第 4 篇](../06-generic/4-errors.md)的 `return_if_error.cpp` |
| `/*upsert=*/false`：用注释标出这个 `false` 是哪个参数。 | 课程没有单独的示例。这是一种常见的可读性习惯。 |

**第一次读容易卡住的地方。** `CheckWritable()` 检查的是引擎有没有进入「失败态」。第 3.4 步会看到，日志同步失败以后引擎就拒绝一切后续写入。宏提前返回时，`lock` 的析构函数照样执行，锁不会漏掉，这正是用 `lock_guard` 而不手写加锁解锁的原因。

### 3.3 总流程：Engine::DoWriteRows

同一个文件的第 262 到 279 行。这是整条链的主干，五件事的顺序全在这一个函数里。

```cpp
absl::StatusOr<WriteResult> Engine::DoWriteRows(std::string_view database, std::string_view table, std::vector<RowInput> rows, bool upsert,
                                                Lsn replay_lsn) {
    HECTOR_RETURN_IF_ERROR(ValidateName("database", database));
    HECTOR_RETURN_IF_ERROR(ValidateName("table", table));
    HECTOR_ASSIGN_OR_RETURN(const std::shared_ptr<Table> target, FindTable(database, table));
    const PrepareMode mode = replay_lsn == 0 ? PrepareMode::kOnline : PrepareMode::kReplay;
    HECTOR_ASSIGN_OR_RETURN(PreparedBatch batch, target->PrepareInsert(std::move(rows), upsert, mode));
    Lsn lsn = replay_lsn;
    if (replay_lsn == 0) {
        HECTOR_ASSIGN_OR_RETURN(const std::string payload, EncodeRows(database, table, upsert, batch.rows));
        const WalRecordType type = upsert ? WalRecordType::kUpsert : WalRecordType::kInsert;
        HECTOR_ASSIGN_OR_RETURN(lsn, LogOnline(TypeOf(type), payload));
    }
    const auto affected = static_cast<RowId>(batch.rows.size());
    target->ApplyInsert(batch.rows);
    target->Publish(affected, batch.tombstoned_row_ids);
    return WriteResult{.affected = affected, .lsn = lsn};
}
```

这一步持有的锁：调用方已经持有 `write_mu_`。`FindTable` 内部会短暂地加目录的读锁 `catalog_mu_`（第 173 行），找到表就放开。

把函数体分成四段读。

**第一段，找表。** `FindTable` 返回 `std::shared_ptr<Table>`。只要 `target` 这个共享指针还在，这张表就不会被销毁，哪怕另一个线程这时删除了表。

**第二段，校验。** `Table::PrepareInsert`（`src/core/table_impl.cpp` 第 362 行起）检查行数上限、主键是否重复、每个字段的类型对不对。它是一个 `const` 成员函数，只检查，不修改表。校验失败时函数直接返回错误，这时日志没写，内存也没动，就像这次请求从未发生。

**第三段，写日志。** `EncodeRows` 把这批行编码成一串字节，`LogOnline` 把它写进日志并同步到磁盘。这一段在 `if (replay_lsn == 0)` 里面，原因见下面的说明。

**第四段，改内存并发布。** `ApplyInsert` 把数据写进内存里的列和索引，`Publish` 让查询能看见新行。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::shared_ptr<Table>`：共享所有权。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的 `shared.cpp` |
| `条件 ? 甲 : 乙`：压缩成一个式子的 `if`。 | [第 2 章第 3 篇](../02-syntax/3-functions.md) |
| `PrepareMode::kOnline`：带作用域的枚举。 | [第 2 章第 2 篇](../02-syntax/2-flow.md) |
| `static_cast<RowId>(...)`：显式类型转换。 | [第 2 章第 1 篇](../02-syntax/1-values.md)的 `casts.cpp` |
| `WriteResult{.affected = affected, .lsn = lsn}`：按成员名初始化结构体。 | 课程没有单独的示例。这是 C++20 的指定初始化，点号后面是成员名，比按位置写更不容易填错。 |

**第一次读容易卡住的地方。** `replay_lsn` 是什么？LSN 是日志序号，每条日志记录有一个递增的编号。这个函数有两个调用方：处理新请求时传 0，表示「这是一次在线写入，需要写日志」；程序重启后重放旧日志时传那条记录的序号，表示「这条数据已经在日志里了，不要再写一遍」。同一个函数服务两种场景，保证了重放时走的校验和修改路径与当初写入时完全相同。

> 📝 **工程经验**：为什么一定是「先写日志，再改内存」？假设反过来，先改了内存、让查询看到了新行，这时进程崩溃，日志还没写。重启以后这行数据就凭空消失了，可是客户端可能已经读到过它。先写日志的话，崩溃只有两种结果：日志没写完，这次写入等于没发生，客户端也没收到成功的回复；日志写完了，重启时重放日志就能把内存恢复出来。两种结果都说得通。这个顺序叫预写日志，[第 9 章](../09-storage/README.md)讲。

### 3.4 写日志并同步：Engine::LogOnline

同一个文件的第 160 到 170 行：

```cpp
absl::StatusOr<Lsn> Engine::LogOnline(uint16_t type, std::string_view payload) {
    // Append 失败：记录没有写入，内存不变，Engine 不进入失败态。
    HECTOR_ASSIGN_OR_RETURN(const Lsn lsn, wal_->Append(type, payload));
    if (absl::Status s = wal_->SyncUpTo(lsn); !s.ok()) {
        // 记录可能已部分落盘、重启后会被回放，内存不再与 WAL 一致。
        failed_ = true;
        spdlog::error("engine entered failed state: {}", s.ToString());
        return s;
    }
    return lsn;
}
```

这一步持有的锁：调用方持有的 `write_mu_`。

这里分两步：`Append` 把记录交给文件，`SyncUpTo` 要求操作系统把它真正写到磁盘上。两步失败以后的处理不一样，注释里写明了原因。

- `Append` 失败：记录没写进去，内存也没改，返回错误就行，引擎还能继续工作。
- `SyncUpTo` 失败：记录可能写进去了一部分，谁也说不准磁盘上现在是什么样。这时内存和磁盘可能已经对不上，引擎把 `failed_` 置为真，从此拒绝所有写入（第 3.2 步的 `CheckWritable` 检查的就是它）。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `wal_->Append(...)`：`wal_` 是指向日志接口的指针，实际执行的是派生类 `FileWal` 的函数。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md)的 `interface.cpp` |
| `if (absl::Status s = ...; !s.ok())`：带初始化的 `if`。 | [第 2 章第 2 篇](../02-syntax/2-flow.md)的 `if_init.cpp` |
| `failed_ = true;`：一个普通的 `bool` 成员，没有用原子变量。 | 它只在持有 `write_mu_` 时读写，由锁保护，所以不需要原子变量。见[第 8 章](../08-concurrency/README.md)。 |

> 📝 **工程经验**：同步失败后「宁可停止服务，也不继续写」，这是数据库里常见的保守做法。原因是同步失败以后，程序无法知道磁盘上到底留下了什么。如果继续接受写入，后面的记录可能接在一条残缺的记录后面，重启时整段日志都无法解析。停下来等人处理，丢的只是可用性；带着不确定的状态继续跑，可能丢的是数据。

### 3.5 把记录写进文件：FileWal::Append

`src/storage/file_wal_impl.cpp` 第 453 到 476 行：

```cpp
absl::StatusOr<Lsn> FileWal::Append(uint16_t type, std::string_view payload) {
    if (payload.size() > std::numeric_limits<uint32_t>::max()) {
        return absl::InvalidArgumentError(absl::StrCat("wal payload too large: ", payload.size(), " bytes"));
    }
    std::lock_guard<std::mutex> lock(mu_);
    if (failed_) {
        return FailedStateError();
    }
    const Lsn lsn = last_lsn_.load(std::memory_order_relaxed) + 1;
    if (lsn > segments_.back().first_lsn && segment_bytes_ + kRecordHeaderSize + payload.size() > options_.segment_bytes) {
        HECTOR_RETURN_IF_ERROR(RotateLocked());
    }
    // 整条记录先编码到内存，再一次写入，失败时不会只写出记录头。
    StringByteWriter record;
    HECTOR_RETURN_IF_ERROR(record.WriteU32(static_cast<uint32_t>(payload.size())));
    HECTOR_RETURN_IF_ERROR(record.WriteU64(lsn));
    HECTOR_RETURN_IF_ERROR(record.WriteU16(type));
    HECTOR_RETURN_IF_ERROR(record.WriteU32(Crc(record.data())));
    HECTOR_RETURN_IF_ERROR(record.WriteU32(Crc(payload)));
    HECTOR_RETURN_IF_ERROR(record.WriteBytes(std::as_bytes(std::span(payload))));
    HECTOR_RETURN_IF_ERROR(WriteLocked(std::as_bytes(std::span(record.data()))));
    last_lsn_.store(lsn, std::memory_order_release);
    return lsn;
}
```

这一步持有的锁：`write_mu_`（调用方持有），加上日志自己的 `mu_`（第 365 行声明）。

中间连续六行 `Write...` 拼出了一条日志记录。把它们按顺序画出来，就是这条记录在文件里的样子：

```text
┌──────────┬──────────┬────────┬────────────┬────────────┬───────────────┐
│ 载荷长度 │ 日志序号 │ 类型   │ 头部校验和 │ 载荷校验和 │ 载荷          │
│ 4 字节   │ 8 字节   │ 2 字节 │ 4 字节     │ 4 字节     │ 长度不固定    │
└──────────┴──────────┴────────┴────────────┴────────────┴───────────────┘
 前 14 个字节先算出「头部校验和」      整个头部一共 22 个字节
```

校验和（CRC）是根据一段字节算出来的一个 32 位数。读的时候重算一遍，和存下来的数不一样，就说明这段字节坏了。这里有两个校验和：一个保护头部的前三个字段，一个保护载荷。第 5 节读恢复代码时会看到它们各自的用处。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::numeric_limits<uint32_t>::max()`：这个类型能表示的最大值。 | 课程没有单独的示例。它是标准库 `<limits>` 里的一个类模板，读法见[第 6 章第 1 篇](../06-generic/1-templates.md)的类型萃取一节。 |
| `last_lsn_.load(...)`、`.store(...)`：读写原子变量。 | [第 8 章](../08-concurrency/README.md)的原子变量一篇 |
| `WriteU32`、`WriteU64`：把整数按固定的字节顺序写出去。 | [第 9 章](../09-storage/README.md)的字节编码一篇 |
| `std::as_bytes(std::span(payload))`：把一段数据当成只读的字节序列来看。 | [第 3 章第 4 篇](../03-memory/4-view.md)的 `bytes.cpp` |
| `RotateLocked`、`WriteLocked`：名字以 `Locked` 结尾。 | 这是一种命名约定，表示「调用我之前，你必须已经持有锁」。 |

**第一次读容易卡住的地方。** 已经有 `mu_` 这把锁了，`last_lsn_` 为什么还要用原子变量？因为有别的线程会在不持有 `mu_` 的情况下读它，例如查询当前写到了第几条日志。写的一方有锁保护，所以读自己刚写的值时用最宽松的 `relaxed` 就够了；写的时候用 `release`，保证不持锁的读者读到新序号时，对应的记录已经写完。内存序在第 8 章讲。

> 📝 **工程经验**：注释说「整条记录先编码到内存，再一次写入」。原因是如果分六次写文件，进程可能在第三次和第四次之间崩溃，文件里留下半个头部。先在内存里拼好再一次写出，虽然仍不能保证这一次写入完整落盘，但把「写了一半」的情况限制在了记录的尾部，恢复时只需要处理「最后一条记录不完整」这一种情形。

### 3.6 要求磁盘真正写入：SyncUpTo 到 FullSync

同一个文件的第 478 到 501 行是三个很短的函数，一个调用一个：

```cpp
absl::Status FileWal::SyncUpTo(Lsn lsn) {
    std::lock_guard<std::mutex> lock(mu_);
    if (failed_) {
        return FailedStateError();
    }
    return SyncLocked(lsn);
}

absl::Status FileWal::SyncLocked(Lsn lsn) {
    // 已被之前的刷盘（可能来自其他线程）覆盖；lsn == 0 也走这里。
    if (lsn <= synced_lsn_) {
        return absl::OkStatus();
    }
    return SyncCurrentLocked();
}

absl::Status FileWal::SyncCurrentLocked() {
    if (auto status = FullSync(file_, segments_.back().path); !status.ok()) {
        failed_ = true;
        return status;
    }
    synced_lsn_ = last_lsn_.load(std::memory_order_relaxed);
    return absl::OkStatus();
}
```

真正干活的 `FullSync` 在第 238 到 241 行：

```cpp
absl::Status FullSync(std::FILE *file, const fs::path &path) {
    if (std::fflush(file) != 0 || ::fcntl(::fileno(file), F_FULLFSYNC) != 0) {
        return ErrnoStatus(errno, "cannot persist", path);
    }
```

这一步持有的锁：`write_mu_` 和日志的 `mu_`。

上一步的 `fwrite` 执行完，数据其实还没到磁盘。它要过三道关：

```text
程序里的缓冲区  ──fflush──▶  操作系统的缓存  ──F_FULLFSYNC──▶  磁盘
 fwrite 写到这里             进程崩溃也不丢                   断电也不丢
```

`std::fflush` 把 C 标准库缓冲区里的数据交给操作系统。`fcntl(..., F_FULLFSYNC)` 是 macOS 上的系统调用，要求操作系统把缓存里的数据真正写到磁盘上再返回。过了第二道关，这条记录才算**持久**。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::FILE *`、`std::fflush`：C 风格的文件接口。 | [第 5 章第 5 篇](../05-standard/5-files.md)讲的是 C++ 的文件流，两者是同一件事的两套接口。 |
| `::fcntl`、`::fileno`：名字前面只有两个冒号。 | 表示从全局命名空间找这个函数，这里指操作系统提供的 C 函数。 |
| `甲 != 0 \|\| 乙 != 0`：前一个条件成立就不再计算后一个。 | [第 2 章第 2 篇](../02-syntax/2-flow.md) |
| `if (auto status = ...; !status.ok())` | [第 2 章第 2 篇](../02-syntax/2-flow.md)的 `if_init.cpp` |

**第一次读容易卡住的地方。** `SyncLocked` 里的 `if (lsn <= synced_lsn_)` 为什么可以直接返回成功？因为一次同步会把文件里当前所有的记录一起落盘。如果别的操作已经同步到了第 9 条，而你要求同步的是第 7 条，那它早就在磁盘上了。

> 📝 **工程经验**：同步是写入路径上最慢的一步，耗时常常是其余所有步骤之和的许多倍，因为它要等磁盘确认。Hector 每次写入都同步一次，换来的保证最简单：客户端收到成功的回复时，数据一定已经在磁盘上。吞吐量更高的系统会把多个事务的日志攒在一起只同步一次，这叫组提交，[Infinity 导读](Infinity.md)的写入链里会看到。

### 3.7 改内存：Table::ApplyInsert

日志已经持久，现在才开始动内存。`src/core/table_impl.cpp` 第 410 到 437 行：

```cpp
void Table::ApplyInsert(std::span<RowInput> rows) {
    const RowId start = written_rows();
    const auto &defs = schema_.columns();
    for (RowInput &row : rows) {
        for (size_t c = 0; c < defs.size(); ++c) {
            Value &value = row.fields.find(defs[c].name)->second;
            ColumnSlot &slot = columns_[c];
            if (slot.dense) {
                slot.dense->Append(std::get<std::vector<float>>(value));
            } else if (slot.sparse) {
                slot.sparse->Append(std::get<SparseVector>(std::move(value)));
            } else {
                slot.scalar->Append(ToScalar(std::move(value)));
            }
        }
        primary_keys_.Append(ScalarValue{row.primary_key});
    }

    // 先写完本批所有列，索引即可通过访问器读取新行。
    const RowId end = written_rows();
    for (RowId id = start; id < end; ++id) {
        IndexRow(id);
    }
    std::unique_lock lock(pk_mu_);
    for (RowId id = start; id < end; ++id) {
        pk_to_row_.insert_or_assign(std::move(rows[id - start].primary_key), id);
    }
}
```

这一步持有的锁：`write_mu_`；最后四行加上主键映射的写锁 `pk_mu_`；`IndexRow` 内部调用图索引的 `Add` 时，会加图索引自己的写锁（`src/index/hnsw/hnsw_impl.cpp` 第 180 行）。

函数分三段。第一段的双重循环把每一行的每个字段追加到对应的列里，Hector 按列存放数据，一列一个容器。第二段对每个新行号调用 `IndexRow`，把它加进索引。第三段更新「主键到行号」的映射。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::span<RowInput> rows`：借用一段连续的元素，并且可以修改它们。 | [第 3 章第 4 篇](../03-memory/4-view.md)的 `mutable_span.cpp` |
| `row.fields.find(名字)->second`：在映射里按键查找，取出值。 | [第 5 章第 3 篇](../05-standard/3-lookup.md)的 `entry.cpp` |
| `std::get<std::vector<float>>(value)`：已知 `variant` 里装的类型，直接取出。 | [第 6 章第 3 篇](../06-generic/3-values.md)的 `alternatives.cpp` |
| `slot.dense->Append(...)`、`slot.dense_index->Add(id)`：通过指针调用，索引那一句是虚函数调用。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md) |
| `std::unique_lock lock(pk_mu_);`：没写尖括号，类型由括号里的锁推断。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `ctad.cpp` |
| `insert_or_assign(键, 值)`：键不存在就插入，存在就覆盖。 | [第 5 章第 3 篇](../05-standard/3-lookup.md) |

**第一次读容易卡住的地方。** 这里用 `std::get` 而不是更安全的 `std::get_if`，类型不对会抛异常，为什么敢这样写？因为第 3.3 步的 `PrepareInsert` 已经逐个字段检查过类型。校验和修改分成两个函数以后，修改这一步可以假定输入全部合法，所以它的返回类型是 `void`：它不会失败。这一点很关键，日志已经写下去了，如果改内存这一步还可能失败，内存和日志就对不上了。

这个函数执行完，新行已经在内存里，但是查询还看不到它们。

### 3.8 让读者看见：Table::Publish

同一个文件的第 462 到 468 行：

```cpp
void Table::Publish(RowId added_rows, std::span<const RowId> tombstones) {
    // Upsert 的新行先于旧行的墓碑可见。
    published_rows_.fetch_add(added_rows, std::memory_order_release);
    for (RowId id : tombstones) {
        tombstones_.Set(id);
    }
}
```

这一步持有的锁：`write_mu_`。`published_rows_` 是原子变量（`src/core/table.cppm` 第 114 行），改它不需要另外加锁。

`published_rows_` 是「已发布的行数」。查询只看行号小于这个数的行。上一步把数据写进了内存，可是这个数没变，所以查询看不到新行。这里一次 `fetch_add` 把它加上新增的行数，从这一刻起新行对查询可见。

```text
行号：      0    1    2    3    4    5
            ├────┴────┴────┤    ├────┤
            已发布，查询可见     已写入，还没发布
                           ▲
                     published_rows_ = 3
                     Publish 之后变成 5
```

墓碑是「这一行已被删除」的标记。普通的 Insert 不产生墓碑；Upsert（主键已存在就覆盖）会把旧行标记成删除。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `fetch_add(数量, std::memory_order_release)`：原子地加上一个数。 | [第 8 章](../08-concurrency/README.md)的原子变量一篇，「发布」示例 |
| `std::span<const RowId>`：只读地借用一段行号。 | [第 3 章第 4 篇](../03-memory/4-view.md)的 `span.cpp` |

**第一次读容易卡住的地方。** 为什么要分成「写入」和「发布」两步，不能一边写一边让人看吗？因为一批行要写很多个列，还要更新索引，这中间的状态是残缺的：某一行可能向量已经写了，主键还没写。查询线程不加写锁，如果它能看到写了一半的行，就会读到不完整的数据。用一个原子的行数做分界，查询要么完全看不到这批行，要么看到的是全部写完的行。

> 📝 **工程经验**：注释「新行先于旧行的墓碑可见」说的是 Upsert 时两个动作的先后。如果反过来先标记旧行删除、再发布新行，中间有一瞬间旧行没了、新行还看不见，恰好在这一瞬间执行的查询会觉得这个主键不存在。按现在的顺序，那一瞬间查询最多同时看到新旧两行，不会漏掉。两种不完美里选了后果更轻的一种。

回到第 3.1 步的入口，`response->set_inserted(...)` 填好回复，`Finish` 把状态转换以后返回给客户端。一次写入到此结束。

## 4. 调用链 B：一次查询

查询链要回答的问题是：在不阻塞写入的前提下，怎样读到一份前后一致的数据，并且从中找出最近的几条？

```text
HectorServiceImpl::Search      第 4.1 步  入口
  ├─ Engine::GetTable                     找表
  ├─ SearchRequestFromProto               把请求转成内部类型
  └─ Table::Search             第 4.2 步  定下这次查询能看到哪些行
       │                       第 4.3 步  拿到索引，逐路搜索
       ├─ HnswIndex::Search    第 4.4 步  从图的顶层走到底层
       │    └─ SearchLayer     第 4.5 步  在一层图里找最近的点
       └─ 取出主键和输出列     第 4.6 步  收尾并返回
```

**这条链同样运行在一个 gRPC 线程上。** 和写入不同的是，它从头到尾不碰 `write_mu_`。所以多个查询可以同时执行，查询和写入也可以同时执行。

### 4.1 入口：HectorServiceImpl::Search

`src/server/hector_service.cpp` 第 142 到 151 行：

```cpp
grpc::Status HectorServiceImpl::Search(grpc::ServerContext * /*context*/, const v1::SearchRequest *request, v1::SearchResponse *response) {
    const absl::Status status = [&]() -> absl::Status {
        HECTOR_ASSIGN_OR_RETURN(auto table, engine_.GetTable(request->database(), request->table()));
        HECTOR_ASSIGN_OR_RETURN(SearchRequest search, SearchRequestFromProto(*request));
        HECTOR_ASSIGN_OR_RETURN(SearchResult result, table->Search(search));
        SearchResultToProto(result, response);
        return absl::OkStatus();
    }();
    return Finish("Search", status);
}
```

这一步持有的锁：没有。`GetTable` 内部短暂地加目录的读锁，找到表就放开。

结构和第 3.1 步的 `Insert` 一模一样：立即调用的 lambda 加上三个宏。读过一个，另一个就不用再费劲了。真实工程里大量代码都是这样「同一个模子」，认出模子以后阅读速度会快很多。

只有一处新东西。`engine_.GetTable` 在 `src/core/engine_impl.cpp` 第 351 到 356 行，它返回的类型是 `std::shared_ptr<const Table>`，多了一个 `const`。拿着这个指针只能调用 `Table` 的 `const` 成员函数，也就是说，查询这条路在类型上就被禁止修改表。`const` 成员函数见[第 4 章第 1 篇](../04-classes/1-data.md)的 `const_method.cpp`。

### 4.2 定下这次查询能看到哪些行：Table::Search 的开头

`src/core/table_impl.cpp` 第 543 到 566 行，中间的参数检查省略了几行：

```cpp
absl::StatusOr<SearchResult> Table::Search(const SearchRequest &request) const {
    // acquire 与 Publish 的 release 配对：row id < published 的列数据都已可见。
    const RowId published = published_rows_.load(std::memory_order_acquire);

    // 先完成全部校验，再调用任何索引。
    const uint32_t top_k = request.top_k;
    if (top_k == 0 || top_k > kMaxTopK) {
        return absl::InvalidArgumentError(absl::StrCat("top_k must be in [1, ", kMaxTopK, "], got ", top_k));
    }
    // ……省略：检查查询路数，准备每一路查询，解析要输出的列……
    std::optional<Bitmap> allow;
    if (!request.filter.conditions.empty()) {
        HECTOR_ASSIGN_OR_RETURN(allow, EvaluateFilter(request.filter, schema_, columns_, published));
    }
    const RowFilter filter(published, &tombstones_, allow.has_value() ? &*allow : nullptr);
```

这一步持有的锁：没有。

函数的第一句就是全篇最值得记住的一行。它把「已发布的行数」读出来存进局部变量 `published`，之后整个查询只用这个局部变量，再也不去读 `published_rows_`。哪怕查询进行到一半时又有新行发布，这次查询也看不到它们。这个数就是这次查询的**一致性边界**。

它和第 3.8 步的 `Publish` 是一对：那边用 `release` 写，这边用 `acquire` 读。这一对内存序保证了：只要读到了新的行数，这些行的列数据就一定已经写好。

最后一行创建了 `RowFilter`，它把「一行算不算可见」的三个条件收在一起：行号小于 `published`；没有被墓碑标记；如果请求带了过滤条件，还要在 `allow` 位图里。后面的索引代码只需要问一句 `filter.Allows(行号)`。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| 函数末尾的 `const`：这个成员函数不修改表。 | [第 4 章第 1 篇](../04-classes/1-data.md)的 `const_method.cpp` |
| `load(std::memory_order_acquire)`：读原子变量。 | [第 8 章](../08-concurrency/README.md)的原子变量一篇，「发布」示例 |
| `std::optional<Bitmap> allow;`：可能有一张位图，也可能没有。 | [第 6 章第 3 篇](../06-generic/3-values.md)的 `missing.cpp` |
| `allow.has_value() ? &*allow : nullptr` | 见下面的说明。 |

**第一次读容易卡住的地方。** `&*allow` 是什么？从里往外读：`*allow` 取出 `optional` 里的那张位图，前面的 `&` 再取这张位图的地址。整句的意思是「有位图就传它的地址，没有就传空指针」。这里用可以为空的指针表示「这个条件可有可无」，[第 3 章第 1 篇](../03-memory/1-address.md)讲过空指针。

> 📝 **工程经验**：注释「先完成全部校验，再调用任何索引」是一条值得学的习惯。原因是索引搜索是整个查询里最贵的部分。如果第二路查询的参数有错，却等第一路搜索完了才发现，前面的计算就白做了。把所有便宜的检查放在所有昂贵的计算之前，错误的请求能以最小的代价被拒绝。

### 4.3 拿到索引，逐路搜索

同一个函数的第 568 到 587 行：

```cpp
    // 同一请求的所有路使用同一代图。
    {
        std::shared_lock lock(index_mu_);
        for (auto &route : routes) {
            route.dense_index = columns_[route.column].dense_index;
        }
    }
    // 单路取 top_k；多路各取实际 candidate_limit。
    const bool single = routes.size() == 1;
    std::vector<std::vector<Hit>> lists;
    lists.reserve(routes.size());
    for (const PreparedRoute &route : routes) {
        const ColumnSlot &slot = columns_[route.column];
        if (const auto *query = std::get_if<std::vector<float>>(&route.query)) {
            lists.push_back(route.dense_index->Search(*query, route.limit, route.params, filter));
        } else {
            const SparseVector &sparse = std::get<SparseVector>(route.query);
            lists.push_back(slot.sparse_index->Search({sparse.indices, sparse.values}, route.limit, filter, route.algorithm));
        }
    }
```

这一步持有的锁：只在开头那对花括号里持有 `index_mu_` 的读锁，出了花括号就放开。

「路」是什么？一次请求可以同时按好几个向量列去查，例如既按图片的向量查，又按文字的向量查，最后把几份结果合并。每一个这样的子查询叫一路。第 1 节的测试只有一路。

开头的花括号是这一段的精华。它在读锁里做的事情只有一件：把每一路要用的索引的共享指针**复制一份**到自己手里。复制完立刻放锁，然后拿着自己的这份指针去搜索。

为什么要这样？Hector 在做快照时会重建图索引，建好以后把 `columns_` 里的指针换成新图。如果查询直接用 `columns_` 里的指针，搜到一半指针被换掉、旧图被销毁，就会访问已经释放的内存。先复制一份共享指针，旧图的引用计数加一，哪怕别人把它从表里换掉了，这次查询用完之前它也不会被销毁。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| 单独的一对花括号 `{ ... }`：人为划出一个作用域，让 `lock` 提前析构。 | [第 3 章第 2 篇](../03-memory/2-lifetime.md)的 `scope_object.cpp` |
| `std::shared_lock lock(index_mu_);`：读锁，多个读者可以同时持有。 | [第 8 章](../08-concurrency/README.md)的锁一篇，`rw.cpp` |
| 复制 `shared_ptr`：引用计数加一。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的 `shared.cpp` |
| `if (const auto *query = std::get_if<...>(&route.query))` | [第 6 章第 3 篇](../06-generic/3-values.md)的 `get_if.cpp` |
| `route.dense_index->Search(...)`：虚函数调用，实际执行的可能是图索引，也可能是逐行扫描的索引。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md)的 `interface.cpp` |
| `lists.reserve(...)` 之后再 `push_back` | [第 5 章第 1 篇](../05-standard/1-containers.md)的 `capacity.cpp` |

> 📝 **工程经验**：「在锁里只复制一个指针，出了锁再干重活」是读多写少的系统里最常用的手法之一。原因是锁保护的时间越短，线程之间互相等待的机会就越少。一次图搜索可能要几毫秒，如果整个搜索都在 `index_mu_` 的读锁里做，重建索引的线程想换指针时就得等所有正在进行的搜索结束。现在读锁只持有几十纳秒，换指针几乎不用等。

### 4.4 从图的顶层走到底层：HnswIndex::Search

读这一步需要先知道 HNSW 是什么，[第 10 章](../10-search/README.md)讲。这里用三句话说个大概：它把所有向量连成一张图，相近的点之间有边；图分好几层，越往上点越少、边跨得越远；搜索从最顶层的入口点出发，每层走到离查询最近的点，再下到下一层继续，到最底层时已经在目标附近了。

`src/index/hnsw/hnsw_impl.cpp` 第 276 到 309 行，这里先贴后半段（第 293 到 309 行）：

```cpp
    thread_local VisitedList visited;
    const auto search = [&](const auto &score) {
        const auto all = RowFilter::AllowAll(accessor_->size());
        std::vector<Hit> entries{score(entry_)};
        for (int layer = max_level_; layer > 0; --layer) {
            entries = SearchLayer(score, entries, layer, 1, all, visited);
        }
        auto hits = SearchLayer(score, entries, 0, ef, filter, visited);
        hits.resize(std::min<size_t>(hits.size(), candidates));
        return hits;
    };
    const auto exact = [&](RowId id) { return Score(query, id); };
    if (!codes_) {
        return search(exact);
    }
    return Rerank(search(codes_->Scorer(query)), top_k, exact);
}
```

这一步持有的锁：函数第一句（第 277 行）`std::shared_lock lock(mu_);` 加了这张图自己的读锁，持有到函数返回。

名叫 `search` 的 lambda 就是上面说的「逐层下降」。`for` 循环从最高层走到第 1 层，每层只找最近的 1 个点（第四个实参是 1），并且不做过滤（用的是 `all`）。循环结束以后在第 0 层做一次宽度为 `ef` 的搜索，这次才用真正的过滤器 `filter`。`ef` 是搜索时保留的候选数，越大结果越准、速度越慢。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `thread_local VisitedList visited;`：每个线程各有一份，线程第一次执行到这里时创建。 | [第 8 章](../08-concurrency/README.md)。它和[第 2 章第 3 篇](../02-syntax/3-functions.md)的局部静态变量相似，区别是每个线程一份。 |
| `[&](const auto &score) { ... }`：泛型 lambda，形参 `score` 本身是一个可调用对象。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `generic_lambda.cpp` |
| `SearchLayer(score, ...)`：把打分函数作为模板参数传进去。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `callable_param.cpp` |
| `std::min<size_t>(甲, 乙)`：显式指定模板实参。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `square_of.cpp` |
| `hits.resize(个数)`：把数组截短。 | [第 5 章第 1 篇](../05-standard/1-containers.md) |

**第一次读容易卡住的地方有两处。**

第一处，`search` 为什么要写成接收 `score` 的 lambda，而不是直接写一段代码？看最后五行。Hector 支持把向量压缩成每个分量一个字节来节省内存，这叫量化，压缩后的数据存在 `codes_` 里。没有量化时，用精确的打分函数 `exact` 搜索。有量化时，先用压缩向量的打分函数 `codes_->Scorer(query)` 搜出一批候选，再用 `exact` 对候选重新精确打分（`Rerank`）。两种情况的搜索流程完全相同，只有打分函数不同，所以把流程写成一个 lambda，把打分函数当参数传进去。

第二处，`visited` 为什么是 `thread_local`？搜索时要记住哪些点已经访问过，这需要一个和总行数一样长的数组。每次查询都新建一个太浪费。做成每个线程一份，同一个线程的下一次查询可以接着用，不同线程之间又互不干扰，不需要加锁。

这个函数的前半段（第 284 到 292 行）还有一条捷径：如果过滤以后可见的行很少，少于 `ef`，就不走图了，直接对这些行逐个精确打分。可见行太少时，图上大部分点都被过滤掉，沿着边走很难凑够结果，反而不如直接算。

> 📝 **工程经验**：上层只找 1 个点并且不做过滤，底层才过滤，这个安排是有意的。原因是上层的任务只是「快速走到目标附近」，一个被删除或者不满足条件的点照样可以当路标。如果在上层就过滤，路标变少，可能走不到真正最近的区域。真实的向量数据库几乎都采用「导航时不过滤，收集结果时才过滤」的做法。

### 4.5 在一层图里找最近的点：SearchLayer

同一个文件的第 94 到 125 行。这是整个工程里语法最密集的一个函数，也是课程第 5、6 两章内容的一次集中演练。

```cpp
template <class ScoreFn>
std::vector<Hit> HnswIndex::SearchLayer(const ScoreFn &score, std::span<const Hit> entries, int layer, uint32_t ef, const RowFilter &filter,
                                        VisitedList &visited, BuildLocks *locks) const {
    visited.Begin(level_.size());
    auto farther = [](const Hit &a, const Hit &b) { return HitLess(b, a); };
    std::priority_queue<Hit, std::vector<Hit>, decltype(farther)> candidates;
    TopK best(ef, level_.size());
    // 导航保留等距点和不可见的桥接点，只有结果堆限制可见性。
    auto offer = [&](Hit hit) {
        if (best.Admits(hit.distance)) {
            candidates.push(hit);
            if (filter.Allows(hit.row_id)) {
                best.Push(hit);
            }
        }
    };
    for (const auto &entry : entries) {
        visited.Mark(entry.row_id);
        offer(entry);
    }
    std::vector<RowId> snapshot;
    while (!candidates.empty() && best.Admits(candidates.top().distance)) {
        const RowId current = candidates.top().row_id;
        candidates.pop();
        for (RowId neighbor : ReadNeighbors(current, layer, locks, snapshot)) {
            if (visited.Mark(neighbor)) {
                offer(score(neighbor));
            }
        }
    }
    return std::move(best).Take();
}
```

这一步持有的锁：调用方持有的图读锁。查询时 `locks` 是空指针，读邻居不再另外加锁。

这个函数维护两个容器。`candidates` 是「还没展开的点」，每次取出离查询最近的一个。`best` 是「目前找到的最好的 `ef` 个结果」。主循环做的事是：取出最近的候选，看它的每个邻居；没访问过的邻居算一次距离，交给 `offer`。`offer` 判断这个点够不够近，够近就放进 `candidates` 等待展开，同时如果它满足过滤条件，就放进 `best`。当最近的候选都比 `best` 里最差的还远时，再找下去也不会更好，循环结束。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `template <class ScoreFn>` 加 `const ScoreFn &score`：可调用对象当模板参数。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `callable_param.cpp` |
| `std::span<const Hit> entries`：只读地借用一段元素。 | [第 3 章第 4 篇](../03-memory/4-view.md)的 `span.cpp` |
| `std::priority_queue<元素, 容器, 比较器类型>`：自定义比较器的优先队列。 | [第 5 章第 4 篇](../05-standard/4-algorithm.md)的 `min_queue.cpp` |
| `decltype(farther)`：取出 lambda 的类型，填进模板实参。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `decay.cpp` |
| `[&](Hit hit) { ... }`：按引用捕获外面的 `best`、`candidates`、`filter`。 | [第 5 章第 4 篇](../05-standard/4-algorithm.md)的捕获方式表 |
| `BuildLocks *locks`：可以为空的指针表示「可有可无」。 | [第 3 章第 1 篇](../03-memory/1-address.md) |
| `std::move(best).Take()`：交出结果数组。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `consume.cpp` |

**第一次读容易卡住的地方有两处。**

第一处，`farther` 这个比较器把 `a`、`b` 交换了位置：`HitLess(b, a)`。`std::priority_queue` 默认把「最大」的元素放在顶上。我们想要的是距离最近的在顶上，于是把比较反过来，让「更远」算作「更小」。第 5 章的 `min_queue.cpp` 用的是同一个技巧。

第二处，`candidates.push(hit)` 在 `if (filter.Allows(...))` 的外面。也就是说，一个不满足过滤条件的点不会进入结果，但仍然会进入候选队列、仍然会被展开。注释里的「不可见的桥接点」就是这个意思：它自己不能当结果，可是通过它能走到别的满足条件的点。

`TopK` 类在 `src/index/top_k.cppm`，它内部是一个建在 `std::vector` 上的堆，堆顶是当前最差的结果，新来的更好就替换堆顶。这正是[第 5 章第 4 篇](../05-standard/4-algorithm.md)的 `heap_on_vector.cpp` 演示的做法。

> 📝 **工程经验**：这个函数是模板，而距离计算走的是函数指针（第 90 行的 `distance_(...)`），两处选择的理由不同。打分函数有「精确」和「量化」两种，每次搜索要调用成千上万次，做成模板参数以后编译器能把它内联进循环。距离函数要在程序启动时根据处理器支持的指令集挑选，这件事编译期定不下来，只能在运行时选，所以用函数指针。能在编译期定的就让编译器去优化，定不了的才留到运行时。

### 4.6 收尾并返回

搜索返回的是一批「行号加距离」。`Table::Search` 的最后一段（`src/core/table_impl.cpp` 第 606 到 617 行）把它们变成客户端要的样子：

```cpp
    result.rows.reserve(ranked.size());
    for (const FusedHit &hit : ranked) {
        SearchResultRow row;
        row.primary_key = std::get<std::string>(primary_keys_.Get(hit.row_id));
        row.score = hit.score;
        row.fields.reserve(output_columns.size());
        for (size_t c : output_columns) {
            row.fields.emplace_back(schema_.columns()[c].name, ToValue(columns_[c].scalar->Get(hit.row_id)));
        }
        result.rows.push_back(std::move(row));
    }
    return result;
}
```

这一步持有的锁：没有。

对每条命中，按行号取出主键和请求指定的输出列。这里读列数据不加锁是安全的，因为这些行号都小于第 4.2 步读到的 `published`，它们的数据在发布之前就已经写完，之后不会再变。

这段代码里的 `reserve`、`emplace_back`、`push_back(std::move(row))` 都在[第 5 章第 1 篇](../05-standard/1-containers.md)讲过，对应 `capacity.cpp` 和 `emplace.cpp`。

回到第 4.1 步，`SearchResultToProto` 把结果填进回复，`Finish` 返回。对于第 1 节的三个点，客户端收到的就是 `p1`、`p0` 和它们的距离平方 0.01、0.81。

## 5. 带读：怎样认出被打断的日志尾部

第 3.5 步把记录写进了日志文件。假设就在写某一条记录的时候断电了，文件末尾留下半条记录。程序重启以后读这个文件，怎样知道读到哪里为止是好的？这是 `src/storage/file_wal_impl.cpp` 里最值得初学者读的一段，它在 `ParseSegment` 函数里。「段」指一个日志文件，日志写到一定大小会换一个新文件。

先回忆第 3.5 步画的记录布局：22 个字节的头部，后面跟着载荷。读的时候按同样的顺序解析。循环的前半部分在第 142 到 162 行，下面省略了兼容旧格式和头部校验的几行：

```cpp
    while (pos < data.size()) {
        const size_t remaining = data.size() - pos;
        bool complete = remaining >= header_size;
        // ……省略：四个局部变量的声明……
        if (complete) {
            StringByteReader reader(data.substr(pos, header_size));
            HECTOR_ASSIGN_OR_RETURN(length, reader.ReadU32());
            HECTOR_ASSIGN_OR_RETURN(lsn, reader.ReadU64());
            HECTOR_ASSIGN_OR_RETURN(type, reader.ReadU16());
            // ……省略：读出两个校验和，并核对头部校验和……
            complete = remaining - header_size >= length;
        }
```

`data` 是整个文件的内容，`pos` 是当前读到的位置。每一轮循环解析一条记录。`complete` 这个变量被赋值了两次，对应两种「不完整」：

- 第一次：剩下的字节连一个头部都不够。这说明头部只写了一半。
- 第二次：头部是完整的，从里面读出了载荷长度 `length`，可是剩下的字节不够这么长。这说明载荷只写了一半。

循环的后半部分在第 163 到 181 行，原样贴出：

```cpp
        if (!complete) {
            if (allow_torn_tail) {
                return absl::OkStatus();
            }
            return absl::DataLossError(absl::StrCat("wal segment ", name, ": incomplete record at offset ", pos));
        }
        if (lsn != next_lsn) {
            return absl::DataLossError(absl::StrCat("wal segment ", name, ": lsn gap, expected ", next_lsn, " but found ", lsn));
        }
        const auto payload = data.substr(pos + header_size, length);
        if (!legacy && payload_crc != Crc(payload)) {
            return absl::DataLossError(absl::StrCat("wal segment ", name, ": bad payload checksum at lsn ", lsn));
        }
        const WalRecord record{lsn, type, std::string(payload)};
        pos += header_size + length;
        valid_end = pos;
        ++next_lsn;
        HECTOR_RETURN_IF_ERROR(on_record(record));
    }
    return absl::OkStatus();
```

前六行就是「识别被打断的尾部」。记录不完整时有两种处理，由参数 `allow_torn_tail` 决定：

- 参数为真：返回**成功**。不完整的尾部不算错误。
- 参数为假：返回数据丢失的错误。

为什么同一种情况有两种处理？因为日志只会在末尾追加。断电只可能打断「最后一个文件的最后一条记录」。所以最后一个文件允许尾部不完整；如果是中间某个文件出现了不完整的记录，那就不可能是断电造成的，只能是文件损坏，必须报错。

接下来的三个检查各防一种情况。把它们和「崩溃可能留下什么」对照起来：

| 文件里的情况 | 哪一行发现 | 怎样处理 |
| --- | --- | --- |
| 最后一条记录的头部或载荷没写完。 | `if (!complete)` | 最后一个文件：当作正常结束。其他文件：报错。 |
| 序号不连续，例如 7 后面是 9。 | `if (lsn != next_lsn)` | 报错，中间丢了记录。 |
| 长度够，但是载荷内容坏了。 | `payload_crc != Crc(payload)` | 报错，校验和对不上。 |
| 记录完整并且校验通过。 | 最后五行 | 交给 `on_record` 处理，`valid_end` 前进到这条记录的末尾。 |

`valid_end` 始终指向「最后一条完整记录的末尾」。函数返回以后，调用方用它来做最后一件事。第 395 到 403 行：

```cpp
    HECTOR_ASSIGN_OR_RETURN(const ScanResult scan, ScanSegments(segments_, snapshot_lsn + 1, [](const WalRecord &) { return absl::OkStatus(); }));
    const Segment &last = segments_.back();
    if (scan.last_valid_end < scan.last_file_size) {
        fs::resize_file(last.path, scan.last_valid_end, ec);
        if (ec) {
            return absl::InternalError(absl::StrCat("cannot truncate wal segment ", last.path.string(), ": ", ec.message()));
        }
        spdlog::warn("wal segment {}: torn tail, truncated {} bytes", last.path.filename().string(), scan.last_file_size - scan.last_valid_end);
    }
```

如果最后一条完整记录的末尾比文件的实际大小小，说明后面有一截残缺的尾巴。`fs::resize_file` 把文件截短到 `valid_end`，把那半条记录切掉。这样下一次追加的新记录会紧跟在最后一条完整记录后面，而不是接在垃圾数据后面。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `data.substr(位置, 长度)`：`data` 是 `std::string_view`，取子串不复制数据。 | [第 3 章第 4 篇](../03-memory/4-view.md) |
| `ReadU32`、`ReadU64`：按固定字节顺序读出整数。 | [第 9 章](../09-storage/README.md)的字节编码一篇 |
| `on_record(record)`：调用传进来的回调。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `callback.cpp` |
| `[](const WalRecord &) { return absl::OkStatus(); }`：什么都不做的 lambda，形参没有名字。 | [第 5 章第 4 篇](../05-standard/4-algorithm.md) |
| `fs::resize_file(路径, 大小, ec)`：最后一个参数接收错误码，这个版本不抛异常。 | [第 5 章第 5 篇](../05-standard/5-files.md)的 `directory.cpp` |

**试一试。** 假设日志里有三条完整的记录，第四条的头部写完了、载荷只写了一半，然后断电。重启时 `on_record` 被调用几次？文件会被截掉多少？答案：三次；截掉的是第四条记录已经写下的全部字节，也就是 22 个字节的头部加上那半段载荷。第四条记录对应的那次写入从未向客户端返回成功（它卡在第 3.6 步的同步之前），所以丢掉它不违背任何承诺。

> 📝 **工程经验**：残缺的尾部为什么要主动截掉，留着不管不行吗？不行。如果不截，下次追加的新记录接在半条记录后面，再下一次重启时，解析到那半条记录就会停下，后面所有的新记录都读不到了，而那些记录是已经向客户端确认过的。「重启时先把日志修整到一个干净的结尾，再开始接受新的写入」是所有预写日志实现都要做的事。

## 6. 线程与锁总表

读并发代码时最容易迷路的问题是「这段代码现在运行在哪个线程上，手里拿着什么锁」。下面两张表把本篇涉及的线程和锁列在一起。

### 一共有哪些线程

| 线程 | 从哪里来 | 执行什么 |
| --- | --- | --- |
| 主线程 | 程序启动。 | `src/server/main.cpp`：打开引擎，启动服务，然后停在第 93 行的 `server->Wait()` 上，直到服务关闭。 |
| 信号线程 | `main.cpp` 第 87 行创建。 | 用 `sigwait` 等待 Ctrl+C 之类的终止信号，收到后调用 `server->Shutdown(...)` 让服务退出。 |
| gRPC 工作线程，有多个 | gRPC 框架内部创建并管理。 | 每个请求由其中一个线程处理。第 3、4 两节的全部代码都运行在这种线程上。 |
| 建图工作线程 | `hnsw_impl.cpp` 第 208 到 224 行，在 `HnswIndex::Build` 里临时创建，建完就 `join`。 | 并行地把点连进图里。只有传入的线程数大于 1 时才会创建。 |

关于建图工作线程要补一句：在这次提交里，服务运行时唯一会重建图的地方是 `src/core/snapshot_impl.cpp` 第 111 行，它传入的线程数是 1，所以不会创建工作线程。多线程建图的路径目前由测试覆盖（`tests/index/hnsw_index_test.cpp`）。

### 一共有哪些锁

| 锁 | 类型 | 声明位置 | 保护什么 | 谁加写锁 | 谁加读锁 |
| --- | --- | --- | --- | --- | --- |
| `write_mu_` | 互斥锁 | `core/core.cppm` 第 136 行 | 所有写入操作互斥；也保护 `failed_`。 | 写入、建表删表、创建快照。 | 没有读锁，查询完全不碰它。 |
| `catalog_mu_` | 读写锁 | `core/core.cppm` 第 144 行 | 「库名到库、表名到表」的目录。 | 建库、删库、建表、删表。 | `FindTable`，查询和写入都会经过。 |
| `pk_mu_` | 读写锁 | `core/table.cppm` 第 117 行 | 主键到行号的映射。 | `ApplyInsert` 的最后一段。 | 校验主键、按主键查行。 |
| `index_mu_` | 读写锁 | `core/table.cppm` 第 106 行 | 每一列的索引指针。 | 快照后替换重建的图。 | 查询开头复制索引指针。 |
| 图的 `mu_` | 读写锁 | `index/hnsw/hnsw.cppm` 第 79 行 | 一张图的全部内部结构。 | `Add`、`Build`。 | `Search`。 |
| 日志的 `mu_` | 互斥锁 | `storage/file_wal_impl.cpp` 第 365 行 | 日志文件和同步进度。 | `Append`、`SyncUpTo`。 | 没有读锁。 |
| `published_rows_` | 原子变量，不是锁 | `core/table.cppm` 第 114 行 | 已发布的行数。 | `Publish` 用 `release` 写。 | `Search` 用 `acquire` 读。 |

表里的路径都省略了开头的 `src/`。

把两条链对照这张表再看一遍，可以得出三个结论。

第一，写入链先拿 `write_mu_`，再在里面按需拿其他的锁；没有任何一处是「先拿了别的锁，再去拿 `write_mu_`」。加锁的顺序固定，就不会出现两个线程互相等对方手里的锁的情况，也就是死锁。

第二，查询链持有读锁的时间都很短（复制指针），只有图的读锁会持有整个搜索的时间。所以写入时往图里加点（图的写锁）要等正在进行的搜索结束，这是这个设计里读写之间唯一明显的等待。

第三，查询不需要 `write_mu_`，靠的是 `published_rows_` 这一个原子变量划出的边界。

> 📝 **工程经验**：Hector 选择「全局只有一个写者」，写入完全串行。这牺牲了写入的并发度，换来的是并发设计大幅简化：写入之间不存在竞争，要考虑的只剩「一个写者和多个读者」。对于读远多于写的向量检索场景，这是合理的取舍。一个工程刚起步时，先用最粗的锁把正确性做对，测出瓶颈以后再细化，比一开始就设计精巧的细粒度锁稳妥得多。[Infinity 导读](Infinity.md)里可以看到另一种做法：允许多个事务同时写，代价是要做冲突检测。

## 7. 读完以后，试着回答

1. 写入的五件事是哪五件？如果进程在「写日志」和「同步」之间崩溃，重启以后这批行在不在？客户端收到过成功的回复吗？
2. `Table::Search` 的第一句读出了 `published`。如果把这一句挪到搜索完成之后再读，可能出什么问题？
3. 第 4.3 步为什么要在读锁里复制 `shared_ptr`，而不是直接使用 `columns_` 里的指针？
4. `SearchLayer` 里，一个不满足过滤条件的点会不会进入 `candidates`？会不会进入 `best`？为什么这样设计？
5. `ParseSegment` 在什么情况下把不完整的记录当作正常结束，什么情况下当作错误？

每一题的答案都在前面对应的小节里。能用自己的话讲出来，这一篇就读懂了。接下来可以读 [Infinity 导读](Infinity.md)，也可以回到[第 12 章](../12-mini-engine/README.md)，看课程自己的小引擎怎样实现同样的流程。
