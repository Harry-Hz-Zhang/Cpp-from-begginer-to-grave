# Infinity 源码导读：先看懂代码的组织方式，再跟两个请求走到底

[回到导读入口](README.md)

Infinity 是一个面向 AI 应用的数据库，支持向量检索、全文检索和普通的 SQL 查询。它的 C++ 引擎有大约两千个源文件，规模是 [Hector](Hector.md) 的几十倍。面对这么大的工程，不可能从头读到尾。这一篇先教你怎样在它里面找东西，再带你跟着一条查询和一次写入走一遍，每一步都先贴真实的源码，再对照课程里的小示例。

建议先读完 [Hector 导读](Hector.md)再读这一篇。两个工程解决的是同一类问题，Hector 小得多，先在它身上建立「写入五件事」和「查询的一致性边界」这两个概念，读 Infinity 会轻松很多。

## 读之前

### 需要先学完哪些章

| 你要读的部分 | 需要先学完 |
| --- | --- |
| 第 1 节，代码的组织方式 | 第 2 到 7 章（其中第 1.7 节的缓冲区句柄学完第 4 章就能读） |
| 第 2、3 节，四行数据和两层循环 | 第 2、3 章 |
| 第 4 节，查询链 | 第 2 到 6 章；第 8 章的线程、条件变量、原子变量 |
| 第 5 节，写入链 | 第 8 章；第 9 章的事务和预写日志 |

### 怎样拿到同一份代码

Infinity 是公开的开源项目，仓库地址是 `https://github.com/infiniflow/infinity`。它的代码每天都在变，这一篇固定使用 `main` 分支上的一次提交，提交号是 `d24c9383364690d5aae4534c452b3a8983c853a3`。下文所有路径都从 Infinity 仓库的根目录算起，所有行号以这次提交为准。

如果你的电脑上已经克隆过这个仓库，不用切换分支就能读到这次提交里的文件。先进入你自己存放 Infinity 的目录，再执行下面的命令。

```bash
cd 你存放Infinity仓库的目录
rev=d24c9383364690d5aae4534c452b3a8983c853a3
git show "${rev}:src/main/query_context_impl.cpp" | nl -ba | sed -n '116,123p'
```

`git show "提交号:文件路径"` 打印那次提交里的文件内容，不会改动你当前打开的分支。`nl -ba` 加行号，`sed -n '116,123p'` 只显示第 116 到 123 行。如果提示找不到这个提交，说明本地仓库比较旧，先执行 `git fetch origin` 把最新的提交取回来。

这个仓库里除了 C++ 引擎，还有 Python 客户端和一套正在开发的 Rust 实现。我们只读 `src/` 目录下的 C++ 引擎。这一篇的结论全部来自阅读源码和仓库里的测试预期，我没有实际启动过 Infinity 服务。

## 1. 先看懂代码是怎样组织的

### 1.1 为什么几乎全是 .cppm 和 _impl.cpp

打开 `src/` 目录，你会发现几乎找不到熟悉的 `.h` 头文件。在这次提交里，`src/` 下有 821 个 `.cppm` 文件和 592 个以 `_impl.cpp` 结尾的文件。原因是 Infinity 全面使用了 C++20 的模块。

模块在[第 7 章](../07-build/README.md)第 5 节讲过。这里只需要记住它和头文件的对应关系：

| 传统写法 | Infinity 的写法 | 里面放什么 |
| --- | --- | --- |
| `queue.h` | `queue.cppm` | 类的声明，对外公开的接口。 |
| `queue.cpp` | `queue_impl.cpp` | 成员函数的函数体。 |
| `#include "queue.h"` | `import :queue;` | 使用别处声明的东西。 |

所以读 Infinity 的办法是：**想知道一个类有哪些成员，打开 `.cppm`；想知道一个函数怎样执行，打开同名的 `_impl.cpp`。** 模板类是例外，模板的函数体必须和声明放在一起（[第 6 章第 1 篇](../06-generic/1-templates.md)讲过原因），所以它们只有 `.cppm`，没有 `_impl.cpp`。

来看两个真实的文件头。`src/common/blocking_queue.cppm` 第 15 到 26 行，去掉空行以后是这样的：

```cpp
export module infinity_core:blocking_queue;
import :default_values;
import std.compat;
import third_party;
import global_resource_usage;
namespace infinity {
export template <typename T>
```

`src/storage/wal/bottom_executor_impl.cpp` 第 15 到 24 行，去掉空行以后：

```cpp
module infinity_core:bottom_executor.impl;
import :bottom_executor;
import :crc;
import :blocking_queue;
import :new_txn;
import :txn_state;
import :logger;
import third_party;
```

逐行解释第一个文件头。

1. `export module infinity_core:blocking_queue;` 声明这个文件是什么。冒号前面的 `infinity_core` 是模块名，冒号后面的 `blocking_queue` 是**分区**名。整个引擎是一个叫 `infinity_core` 的大模块，每个 `.cppm` 文件是它的一个分区。
2. `import :default_values;` 以冒号开头，表示导入**同一个模块里**的另一个分区。
3. `import std.compat;` 导入整个标准库。所以 Infinity 的文件里看不到 `#include <vector>` 这样的行。
4. `import third_party;` 导入一个专门转手第三方库的模块。
5. `export template <typename T>`：类前面的 `export` 表示这个类可以被导入它的文件使用。

第二个文件头的第一行没有 `export`，分区名多了 `.impl` 后缀，这是实现文件的写法。它的第二行 `import :bottom_executor;` 导入的正是自己对应的接口。

> 📝 **工程经验**：Infinity 为什么要从头文件迁移到模块？主要原因是编译速度。头文件是文字替换，一千个源文件都 `#include <vector>`，`<vector>` 的几万行就要被解析一千遍（[第 6 章第 4 篇](../06-generic/4-errors.md)用 `clang++ -E` 看到过，一个 `#include <iostream>` 展开后有八万多行）。模块只编译一次，别处导入的是编译好的结果。对一个上千文件的工程，这个差别是从「改一行等半小时」到「等几分钟」。代价是对编译器和构建工具的版本要求很高，所以它的构建环境比 Hector 复杂得多。

### 1.2 怎样从一个 import 找到对应的文件

读代码时看到 `import :new_txn;`，想知道它在哪个文件里。分区名通常和文件名相同，但是文件可能在任何一个子目录下。最可靠的办法是搜索那一行声明：

```bash
git grep -n 'export module infinity_core:new_txn;' "$rev" -- src
```

搜到的那个 `.cppm` 文件就是接口，它旁边同名的 `_impl.cpp` 就是实现。

反过来，想知道一个函数的函数体在哪里，直接搜「类名加两个冒号加函数名」：

```bash
git grep -n 'NewTxn::Commit(' "$rev" -- src
```

这两条命令是读 Infinity 时用得最多的工具，下面每一步给出的文件位置，你都可以用它们自己找一遍。

### 1.3 到处出现的短类型名

Infinity 的代码里很少见到 `int`、`unsigned long`，取而代之的是一批很短的名字。它们都定义在 `src/common/infinity_type.cppm` 第 8 到 31 行：

```cpp
    using i8 = int8_t;
    using i16 = int16_t;
    using i32 = int32_t;
    using i64 = int64_t;

    using u8 = uint8_t;
    using u16 = uint16_t;
    using u32 = uint32_t;
    using u64 = uint64_t;
```

读法很规律：`i` 是有符号整数，`u` 是无符号整数，后面的数字是位数。同一个文件稍后还有 `using f32 = float;` 和 `using f64 = double;`。`using 新名字 = 旧类型;` 是给类型起别名，[第 6 章第 1 篇](../06-generic/1-templates.md)的 `member_type.cpp` 用过。

另一批别名带着业务含义，它们的底层类型同样是整数：

| 别名 | 底层类型 | 表示什么 |
| --- | --- | --- |
| `TxnTimeStamp` | `uint64_t` | 事务的时间戳。 |
| `TransactionID` | `uint64_t` | 事务的编号。 |
| `SegmentID` | `uint32_t` | 段号。一张表的数据分成若干段。 |
| `BlockID` | `uint16_t` | 块号。一个段再分成若干块。 |
| `ColumnID` | `uint64_t` | 列号。 |

> 📝 **工程经验**：给整数起这么多别名有两个原因。第一，数据库要把数据写进文件，每个字段占几个字节必须是确定的。`int` 在不同平台上位数可能不同，`i32` 一眼就能看出是 4 个字节。第二，`SegmentID` 和 `BlockID` 虽然都是整数，但是函数签名写成 `(SegmentID segment_id, BlockID block_id)` 以后，读的人立刻知道每个参数的含义。要注意别名只是换了个名字，编译器并不会阻止你把一个 `BlockID` 传给需要 `SegmentID` 的参数。[第 2 章](../02-syntax/1-values.md)的 `row_id.cpp` 是同一种做法的最小例子。

### 1.4 错误处理的约定

Infinity 的做法在[第 6 章第 4 篇](../06-generic/4-errors.md)的末尾带读过，这里只列结论，读代码时照这张表辨认：

| 看到的写法 | 意思 |
| --- | --- |
| 函数返回 `Status` | 调用方要检查 `status.ok()`。 |
| `RecoverableError(status);` | 抛出异常。这是外部原因造成的错误，例如表不存在。当前这条语句失败并回滚，服务继续运行。 |
| `UnrecoverableError("...");` | 抛出异常。这是「代码写错了才会走到」的情况，相当于一条断言。 |
| `Status::OK()`、`Status::某种错误(...)` | 用工厂函数创建状态对象。 |

这两个函数在这次提交的 `src/` 里一共被调用了三千多次。看到它们时记住一点：**这一行之后的代码不会执行。**

### 1.5 目录地图和建议的阅读顺序

`src/` 下的一级目录按「一条 SQL 语句经过的顺序」排列，大致是这样的：

```text
network    接收网络请求
   ▼
parser     把 SQL 文本变成语法树
   ▼
planner    把语法树变成逻辑计划，再做优化
   ▼
executor   把逻辑计划变成物理算子，并执行它们
scheduler  把执行任务分配给工作线程
   ▼
storage    事务、预写日志、数据文件、各种索引
```

另外还有 `common`（各层共用的工具）、`function`（SQL 函数）、`expression`（表达式）和 `main`（把上面各层串起来的总入口）。

不要按这个顺序从上往下读。建议的顺序是由浅入深：

| 顺序 | 读什么 | 文件 | 为什么先读它 |
| --- | --- | --- | --- |
| 1 | 类型别名 | `src/common/infinity_type.cppm` | 三十行，读完就认识了全工程的基本词汇。 |
| 2 | 阻塞队列 | `src/common/blocking_queue.cppm` | 一个完整的类模板，用到互斥锁和条件变量，两百来行。 |
| 3 | 逐行扫描 | `src/storage/knn_index/knn_flat/knn_flat_l2.cppm` | 最朴素的向量搜索，两层循环。本篇第 3 节带读。 |
| 4 | 查询的总流程 | `src/main/query_context_impl.cpp` | 一个函数把解析、计划、优化、执行串起来。本篇第 4 节带读。 |
| 5 | 调度器 | `src/scheduler/task_scheduler_impl.cpp` | 工作线程怎样取任务。 |
| 6 | 事务提交 | `src/storage/new_txn/new_txn_impl.cpp` | 本篇第 5 节带读其中的一小段。 |
| 7 | 图索引 | `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` | 模板用得最重的地方，放在最后。 |

`parser` 目录里有大量由工具生成的代码，`planner` 里的优化器涉及很多数据库理论，这两处第一遍都可以不读。

<a id="build"></a>
### 1.6 这个工程是怎样构建的

这一小节只读不运行。完整构建 Infinity 要先下载并编译几十个第三方库，本导读没有在本机构建过它。读它的构建清单是为了看[第 7 章](../07-build/README.md)和[第 11 章](../11-frameworks/README.md)学的 CMake 命令在大工程里怎样使用。

根目录的 `CMakeLists.txt` 第 33 到 41 行定下了三条硬性要求，下面去掉了中间无关的几行：

```cmake
project(infinity VERSION 0.7.5)

set(CMAKE_CXX_STANDARD 23)

if (NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(FATAL_ERROR "This project requires the Ninja generator. ...")
```

工程名叫 `infinity`；使用 C++23 标准；生成器必须是 Ninja，否则直接报错停止。要求 Ninja 是因为 C++20 模块需要构建工具先扫描出文件之间的导入关系，再决定编译顺序。CMake 的 Ninja 生成器支持这件事，常见的 Makefile 生成器不支持。

第三方库从两条路进来，这就是其他章节提到的**两种引入方式**。

**第一条路：vcpkg 加 `find_package`。** vcpkg 是一个专门管理 C++ 第三方库的程序。根目录的 `vcpkg.json` 列出了需要的库，例如第 31 行的 `"rocksdb"`。`CMakeLists.txt` 第 15 到 28 行自动找到 vcpkg 提供的工具链文件，之后从第 95 行起是一长串 `find_package`：

```cmake
find_package(absl CONFIG REQUIRED)
find_package(Arrow CONFIG REQUIRED)
find_package(Boost REQUIRED COMPONENTS asio)
find_package(CLI11 CONFIG REQUIRED)
```

每一行让 CMake 去找一个已经由 vcpkg 下载并编译好的库。`REQUIRED` 表示找不到就报错。

**第二条路：源码直接放在仓库里。** 第 328 行是 `add_subdirectory(third_party EXCLUDE_FROM_ALL)`。`third_party` 目录里放着一些第三方库的源码，和工程自己的代码一起编译。`EXCLUDE_FROM_ALL` 表示这些库里只有被别的目标用到的部分才会编译。

引擎本身是一个库。`src/CMakeLists.txt` 第 238 行起：

```cmake
add_library(infinity_core
        ${infinity_cpp}
        ${planner_cpp}
        ${scheduler_cpp}
        ${storage_cpp}
        # ……省略：其余几个目录的实现文件……
)

target_sources(infinity_core
        PUBLIC
        FILE_SET core_cxx_modules TYPE CXX_MODULES FILES
        ${main_cppm}
        ${infinity_cppm}
        ${common_cppm}
        # ……省略：其余几个目录的模块接口文件……
```

`add_library` 列出的是全部 `_impl.cpp` 实现文件。`target_sources` 里的 `FILE_SET ... TYPE CXX_MODULES FILES` 是 CMake 专门为模块准备的写法，它告诉 CMake「下面这些 `.cppm` 是模块接口文件，要先于导入它们的文件编译」。库的名字 `infinity_core` 和第 1.1 节看到的模块名相同。第 315 行的 `add_executable(infinity ...)` 再把这个库链接成服务程序。

> 📝 **工程经验**：Hector 的第三方库少，用 `find_package` 找本机已有的库，再加 `FetchContent` 在配置时下载几个，就够了。Infinity 依赖几十个库，其中不少需要特定版本甚至打过补丁，靠每个开发者自己在系统里安装根本对不齐，所以它用 vcpkg 把「需要哪些库、哪个版本」写进仓库里的一份清单，所有人得到的依赖都一样。工程越大，「让每个人构建出同样的东西」就越值得专门用一个工具来保证。

<a id="memory"></a>
### 1.7 用一个小类练手：缓冲区句柄的复制、移动和析构

在进入调用链之前，先完整读一个只有五十行实现的小类。它把[第 4 章第 2 篇](../04-classes/2-lifetime.md)讲的拷贝构造、移动构造和析构全用上了。

先说它解决什么问题。Infinity 把磁盘上的数据读进内存里的一块块缓冲区。内存不够时，要把暂时没人用的缓冲区腾出来。「有没有人在用」靠一个计数记录：`BufferObj` 代表一块缓冲区，它的成员 `rc_` 是当前使用者的个数。`BufferHandle` 是使用者手里拿的**句柄**，只有两个成员（`src/storage/buffer/buffer_handle.cppm` 第 50 到 52 行）：

```cpp
    BufferObj *buffer_obj_{};

    void *data_{};
```

一个指针指向缓冲区对象，一个指针指向数据。句柄不拥有数据，它只代表「我正在用」。

句柄从 `BufferObj::Load` 得到。这个函数在加锁后做 `++rc_`（`buffer_obj_impl.cpp` 第 171 行），然后返回 `BufferHandle(this, data)`（第 179 行）。所以第一个句柄出现时，计数是 1。

下面三段都在 `src/storage/buffer/buffer_handle_impl.cpp`。第 28 到 32 行是拷贝构造函数：

```cpp
BufferHandle::BufferHandle(const BufferHandle &other) : buffer_obj_(other.buffer_obj_), data_(other.data_) {
    if (buffer_obj_) {
        buffer_obj_->LoadInner();
    }
}
```

冒号后面是成员初始化列表，把两个指针照抄过来。数据没有复制。函数体里的 `LoadInner()` 做的事就是加锁后 `++rc_`（`buffer_obj_impl.cpp` 第 419 到 425 行）。复制一个句柄，多出来的只是一个使用者。

第 46 到 49 行是移动构造函数：

```cpp
BufferHandle::BufferHandle(BufferHandle &&other) : buffer_obj_(other.buffer_obj_), data_(other.data_) {
    other.buffer_obj_ = nullptr;
    other.data_ = nullptr;
}
```

`BufferHandle &&` 是右值引用，表示对方即将不用了。这里同样照抄两个指针，然后把对方的两个指针清空，计数不变。使用者没有变多，只是换了一个对象来代表它。

第 62 到 74 行是析构函数：

```cpp
BufferHandle::~BufferHandle() {
    if (buffer_obj_) {
        try {
            buffer_obj_->UnloadInner();
        } catch (const std::exception &e) {
            // A destructor is implicitly noexcept: an exception escaping here would call
            // std::terminate and bypass every handler above, taking down the whole server.
            LOG_CRITICAL(e.what());
        }
    }
    buffer_obj_ = nullptr;
    data_ = nullptr;
}
```

`if (buffer_obj_)` 这个判断和移动构造配套：被移走的句柄指针是空的，析构时什么都不做，计数不会被多减一次。`UnloadInner()` 做 `--rc_`，减到 0 时这块缓冲区就可以被腾出来（`buffer_obj_impl.cpp` 第 442 行起）。

把这三个函数连起来，推演一次计数的变化：

| 执行的语句 | 调用了哪个函数 | `rc_` |
|---|---|---|
| `auto a = buf->Load();` | `Load` | 1 |
| `auto b = a;` | 拷贝构造 | 2 |
| `auto c = std::move(a);` | 移动构造，`a` 被清空 | 2 |
| `c` 离开作用域 | 析构 | 1 |
| `b` 离开作用域 | 析构 | 0 |
| `a` 离开作用域 | 析构，指针为空，什么都不做 | 0 |

局部对象按定义的相反顺序销毁，所以先是 `c`，再是 `b`，最后是 `a`。这张表是照着上面的代码推出来的，没有运行。仓库里的单元测试验证了其中「创建」和「销毁」两步（`src/unit_test/storage/buffer/buffer_handle_ut.cpp` 第 70 到 90 行）：花括号里 `Load` 一次后断言 `rc()` 等于 1，出了花括号断言等于 0，再连续 `Load` 两次后断言等于 2。

每个写法对应课程的位置：

- 拷贝构造、移动构造、析构的写法和调用时机，见[第 4 章第 2 篇](../04-classes/2-lifetime.md)。其中「复制一个句柄，多出来的是什么？」一节的 [handle.cpp](../04-classes/lifetime/handle.cpp) 用 `std::shared_ptr` 演示了同一种设计，那里的 `use_count()` 相当于这里的 `rc_`。
- 移动之后把对方指针置空，见同一篇「移动之后，原对象里还剩什么？」一节和 [move_buffer.cpp](../04-classes/lifetime/move_buffer.cpp)。
- `try` 和 `catch`，见[第 6 章第 4 篇](../06-generic/4-errors.md)。

第一次读可能卡住的地方是析构函数里那个 `try`。第 1.4 节说过，Infinity 用抛异常的方式报告错误，`UnloadInner()` 发现状态不对时就会抛。而析构函数默认带有「不抛异常」的承诺，异常一旦从析构函数里跑出去，程序会立刻被终止。源码里的英文注释说的正是这件事。所以这里把异常接住，记一条日志，让服务继续运行。

> 📝 **工程经验**：Infinity 没有直接用 `std::shared_ptr` 来计数，因为它在计数变化时要做的事比「归零就释放」多。`UnloadInner()` 减到 0 以后不销毁缓冲区，常见的情况是调用 `buffer_mgr_->PushGCQueue(this)`（`buffer_obj_impl.cpp` 第 458 行），把这一块登记到缓冲区管理器的待回收队列里，数据仍留在内存里，什么时候真的腾走由管理器决定。数据库的缓冲区通常都这样设计：有人在用的块绝对不能腾走，没人用的块尽量留着，下次再读就不用访问磁盘。标准库的智能指针表达不了「没人用，但先留着」这个状态，所以要自己写句柄。

<a id="four"></a>
## 2. 四行数据怎样选出两个结果？

读查询代码之前，先亲手算一遍答案。原始数据在 `test/data/csv/embedding_float_dim4.csv`，只有四行：

```text
2,"[0.1, 0.2, 0.3, -0.2]"
4,"[0.2, 0.1, 0.3, 0.4]"
6,"[0.3, 0.2, 0.1, 0.4]"
8,"[0.4, 0.3, 0.2, 0.1]"
```

第一列叫 `c1`，是一个整数。第二列叫 `c2`，每行有四个小数，这四个数放在一起就是一个四维向量。

`test/sql/dql/knn/embedding/test_knn_l2_filter.slt` 第 33 行用 SQL 提了一个问题：

```sql
SELECT c1 FROM test_knn_l2_filter SEARCH MATCH VECTOR (c2, [0.3, 0.3, 0.2, 0.2], 'float', 'l2', 2) WHERE c1 < 7;
```

翻译成人话：给定向量 `[0.3, 0.3, 0.2, 0.2]`，在 `c1 < 7` 的行里，哪两行的 `c2` 离它最近？只要返回这两行的 `c1`。`'l2'` 表示用欧氏距离，最后的 `2` 表示要两条。

| `c1` | `c2` 的四个坐标 | 距离的平方 | 满足 `c1 < 7` 吗？ |
| --- | --- | ---: | --- |
| 2 | `[0.1, 0.2, 0.3, -0.2]` | 0.22 | 满足 |
| 4 | `[0.2, 0.1, 0.3, 0.4]` | 0.10 | 满足 |
| 6 | `[0.3, 0.2, 0.1, 0.4]` | 0.06 | 满足 |
| 8 | `[0.4, 0.3, 0.2, 0.1]` | 0.02 | 不满足 |

距离的平方怎样算？以最后一行为例，逐个坐标减去查询向量的对应坐标，差是 0.1、0、0、−0.1。每个差乘以自己再相加，得到 0.02。

**预期答案是 6 和 4。** `c1` 为 8 的那一行离查询最近，可是它不满足条件。这里藏着理解「过滤」最重要的一点：如果程序先取全表最近的两行（8 和 6），再去掉不满足条件的 8，就只剩一行 6，把 4 漏掉了。所以过滤必须在「挑选最近的行」的过程中进行，而不能放在最后。Hector 导读第 4.5 步的 `SearchLayer` 里，过滤器同样是在往结果堆里放的时候才判断的。

**试一试。** 把要取的数量从 2 改成 13，条件不变。同一个测试文件的第 39 到 43 行给出的答案是 6、4、2。表里只有三行满足条件，所以最多返回三行。

<a id="loop"></a>
## 3. 两层循环：最朴素的向量搜索

怎样找最近的行？最直接的办法是把查询向量和每一行都算一次距离。`src/storage/knn_index/knn_flat/knn_flat_l2.cppm` 第 54 到 76 行就是这样做的：

```cpp
    void Search(const DistType *base, u16 base_count, u32 segment_id, u16 block_id) final {
        if (!begin_) {
            UnrecoverableError("KnnFlatL2 isn't begin");
        }

        this->total_base_count_ += base_count;

        if (base_count == 0) {
            return;
        }

        u32 segment_offset_start = block_id * DEFAULT_BLOCK_CAPACITY;

        for (u64 i = 0; i < this->query_count_; ++i) {
            const DistType *x_i = queries_ + i * this->dimension_;
            const DistType *y_j = base;

            for (u16 j = 0; j < base_count; ++j, y_j += this->dimension_) {
                auto l2 = L2Distance<DistType>(x_i, y_j, this->dimension_);
                result_handler_->AddResult(i, l2, RowID(segment_id, segment_offset_start + j));
            }
        }
    }
```

这个函数处理一个数据块。`base` 指向这个块里所有向量的起点，这些向量一个挨一个连续存放。用上一节的四行数据来理解，内存里是连续的十六个小数：

```text
base 指向这里
  ▼
┌─────┬─────┬─────┬──────┬─────┬─────┬─────┬─────┬─────┬ ─ ─
│ 0.1 │ 0.2 │ 0.3 │ -0.2 │ 0.2 │ 0.1 │ 0.3 │ 0.4 │ 0.3 │ ……
└─────┴─────┴─────┴──────┴─────┴─────┴─────┴─────┴─────┴ ─ ─
  第 0 行（j = 0）          第 1 行（j = 1）          第 2 行
  y_j 起初指向这里          y_j 加 4 以后指向这里
```

外层循环选查询向量，这个例子只有一个查询，`i` 只取 0。内层循环每比较完一行，`y_j += this->dimension_` 让指针向后跨过 4 个元素，正好落在下一行的第一个坐标上。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `const DistType *base`：指向只读数据的指针。`DistType` 是模板参数，这里代表 `float`。 | [第 3 章第 1 篇](../03-memory/1-address.md)的 `readonly.cpp`；[第 6 章第 1 篇](../06-generic/1-templates.md) |
| `queries_ + i * this->dimension_`、`y_j += this->dimension_`：指针加整数。 | [第 3 章第 1 篇](../03-memory/1-address.md)的 `offset.cpp` |
| `for (...; ++j, y_j += ...)`：循环的第三部分用逗号写了两个动作。 | 课程没有单独的示例。逗号把两个表达式连在一起，从左到右依次执行。 |
| `L2Distance<DistType>(...)`：显式指定模板实参。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `square_of.cpp` |
| 函数末尾的 `final`：这个虚函数不允许派生类再重写。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md) |
| `RowID(segment_id, segment_offset_start + j)`：用段号和段内偏移构造一个行的位置。 | [第 9 章](../09-storage/README.md)的存储布局一篇 |

**第一次读容易卡住的地方。** 为什么到处写 `this->dimension_` 而不直接写 `dimension_`？因为这个类继承自一个模板基类，`dimension_` 是基类的成员。在模板里，编译器读到 `dimension_` 时还不知道基类具体是什么，不敢认定它是成员。写上 `this->` 就是明确告诉编译器「去对象的成员里找」。这和[第 6 章第 1 篇](../06-generic/1-templates.md)讲的依赖名是同一类问题。

**盖住源码想一想。** 内层循环第三次执行时，`y_j` 指向哪个数？它已经加了两次 4，跨过 8 个元素，指向第三行的第一个坐标 0.3。如果把步长误写成 1，第二次比较就会从第一行的第二个坐标开始，四个数错位成了另一个向量。

> 📝 **工程经验**：这个函数没有筛选「最近的几个」，它把每一行的距离都交给了 `result_handler_->AddResult`。把「算距离」和「挑前几名」拆成两个对象，原因是这两件事各有好几种做法：距离有欧氏、内积、余弦，挑选可以用堆、也可以用别的结构。拆开以后可以自由组合，不用为每一种组合各写一份循环。逐行扫描虽然慢，却是所有索引的基准：它一定能找到真正最近的行，图索引的结果好不好，就是拿它来对比的。

<a id="query"></a>
## 4. 调用链一：一条向量查询

上一节的两层循环只是最底下的一小块。从收到 SQL 文本到返回结果，中间要经过很多层。完整的链有十八跳，这里挑其中七步细读，其余的用一句话带过。

```text
SQL 文本
  ▼
QueryContext::Query            解析：文本变成语法树
  ▼
QueryStatement                 第 4.1 步  冲突时重试
  ▼
QueryStatementInternal         第 4.2 步  计划、优化、切片、调度
  ▼
TaskScheduler                  第 4.3 步  把任务交给工作线程
  ▼
PhysicalKnnScan::Execute       第 4.4 步  多个线程怎样分工
  ▼
HnswHandler::SearchIndex       第 4.5 步  找到具体的索引类型
  ▼
KnnHnsw::KnnSearchInner        第 4.6 步  在图上搜索
  ▼
Notifier::Wait                 第 4.7 步  发起查询的线程等结果
```

**这条链涉及两种线程。** 第 4.1、4.2、4.7 步运行在「发起查询的线程」上，也就是处理这个网络连接的线程。第 4.4 到 4.6 步运行在调度器的「工作线程」上。两种线程在第 4.3 步交接。这是和 Hector 最大的不同：Hector 的一次查询从头到尾在一个线程上，Infinity 把一次查询拆成多个任务，分给多个线程并行执行。

### 4.1 冲突时重试：QueryStatement

`src/main/query_context_impl.cpp` 第 116 到 123 行：

```cpp
QueryResult QueryContext::QueryStatement(const BaseStatement *base_statement) {
    QueryResult query_result;
    do {
        query_result = QueryStatementInternal(base_statement);
    } while (!query_result.status_.ok() && query_result.status_.code_ == ErrorCode::kTxnConflict);

    return query_result;
}
```

运行在：发起查询的线程。持有的锁：没有。

`base_statement` 是解析好的语法树。SQL 文本在同一个文件第 89 行的 `QueryContext::Query` 里被解析成语法树，解析器是用工具生成的，不需要读。

这个函数只做一件事：执行语句；如果失败的原因是「事务冲突」，就重新执行一遍，直到成功或者遇到别的错误。事务冲突指两个事务同时修改了同一份数据，其中一个必须重来，第 5 节会看到冲突是在哪里检测的。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `do { ... } while (条件);`：先执行一次，再判断要不要重复。 | [第 2 章第 2 篇](../02-syntax/2-flow.md) |
| `const BaseStatement *`：指向基类的指针，实际指向的是某一种具体语句。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md)的 `interface.cpp` |
| `ErrorCode::kTxnConflict`：带作用域的枚举。 | [第 2 章第 2 篇](../02-syntax/2-flow.md) |

### 4.2 一个函数串起全部阶段：QueryStatementInternal

同一个文件的第 215 到 261 行是全工程最适合当作「总目录」来读的一段。下面去掉了计时用的 `StartProfile`、`StopProfile` 和注释，只留主干：

```cpp
        std::shared_ptr<BindContext> bind_context;
        auto status = logical_planner_->Build(base_statement, bind_context);
        if (!status.ok()) {
            RecoverableError(status);
        }
        logical_plans = logical_planner_->LogicalPlans();

        for (auto &logical_plan : logical_plans) {
            optimizer_->optimize(logical_plan, base_statement->type_);
        }

        for (auto &logical_plan : logical_plans) {
            auto physical_plan = physical_planner_->BuildPhysicalOperator(logical_plan);
            physical_plans.push_back(std::move(physical_plan));
        }

        plan_fragment = fragment_builder_->BuildFragment(physical_plan_ptrs);

        notifier = std::make_unique<Notifier>();
        FragmentContext::BuildTask(this, nullptr, plan_fragment.get(), notifier.get());

        scheduler_->Schedule(plan_fragment.get(), base_statement);
        query_result.result_table_ = plan_fragment->GetResult();
```

运行在：发起查询的线程。持有的锁：没有。

这二十行里出现了好几个数据库的术语。每个术语对应一行代码，一次认一个：

| 第几段 | 代码 | 这个阶段做什么 |
| --- | --- | --- |
| 1 | `logical_planner_->Build(...)` | 生成**逻辑计划**：一棵描述「要做什么」的树，例如「扫描这张表，找最近的 2 行，只留 `c1` 列」。 |
| 2 | `optimizer_->optimize(...)` | **优化**：在不改变结果的前提下改写这棵树，例如发现这一列有索引，就把逐行扫描换成走索引。 |
| 3 | `BuildPhysicalOperator(...)` | 生成**物理计划**：把「要做什么」变成「具体怎么做」。树上每个节点是一个**算子**，例如 `PhysicalKnnScan`。 |
| 4 | `BuildFragment(...)` | 把算子树切成几个**片段**，每个片段可以独立地并行执行。 |
| 5 | `BuildTask(...)` | 给每个片段创建若干个**任务**。一个任务是一个线程一次要干的活。 |
| 6 | `Schedule(...)` | 把任务交给**调度器**，由它分配给工作线程。 |
| 7 | `GetResult()` | 等所有任务完成，取回结果。 |

第 12 章的小引擎把这些阶段合在了一个函数里。真实数据库把它们拆开，是因为每个阶段都很复杂，而且同一份逻辑计划可以有多种物理执行方式。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `if (!status.ok()) { RecoverableError(status); }`：检查状态，失败就抛异常。 | [第 6 章第 4 篇](../06-generic/4-errors.md)末尾的带读 |
| `std::shared_ptr`、`std::make_unique`、`.get()`：智能指针，以及从中取出裸指针借给别人用。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的 `unique.cpp`、`borrow.cpp` |
| `physical_plans.push_back(std::move(physical_plan))`：把独占指针转交给容器。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的「独占指针不能复制，只能转交」 |
| `logical_planner_->Build(...)`：通过成员指针调用，各个计划器都是独立的对象。 | [第 4 章第 3 篇](../04-classes/3-polymorphism.md)的「组合」 |

**第一次读容易卡住的地方。** 这里既有 `std::unique_ptr`，又到处在用 `.get()` 传裸指针，所有权到底归谁？规则是：`QueryContext` 用智能指针**拥有**这些对象，传给下层的裸指针只是**借用**。下层用完就完，不负责释放。这正是第 3 章「从函数签名读出所有权」那一节讲的约定。

> 📝 **工程经验**：把「要做什么」（逻辑计划）和「怎么做」（物理计划）分成两层，是关系数据库几十年沉淀下来的设计。原因是用户写的 SQL 只描述想要的结果，而同一个结果往往有好几种算法能得到，它们的速度可能差几个数量级。分层以后，优化器可以在逻辑层面放心地改写，不用关心执行细节；增加一种新的索引时，只需要新增一个物理算子和一条优化规则，其余部分不用动。

### 4.3 把任务交给工作线程：TaskScheduler

调度器在启动时创建工作线程。`src/scheduler/task_scheduler_impl.cpp` 第 78 到 87 行：

```cpp
    for (u64 worker_id = 0; worker_id < worker_count_; ++worker_id) {
        const u64 cpu_id = cpu_id_vec[worker_id];
        std::unique_ptr<FragmentTaskBlockQueue> worker_queue = std::make_unique<FragmentTaskBlockQueue>("TaskScheduler");
        std::unique_ptr<std::thread> worker_thread = std::make_unique<std::thread>(&TaskScheduler::WorkerLoop, this, worker_queue.get(), worker_id);
        // Pin the thread to specific cpu
        ThreadUtil::pin(*worker_thread, cpu_id);

        worker_array_.emplace_back(cpu_id, std::move(worker_queue), std::move(worker_thread));
        worker_workloads_[worker_id] = 0;
    }
```

运行在：程序启动时的主线程。

循环每一轮做三件事：创建一个队列，创建一个线程，把这个线程固定在一个处理器核心上。重点是**每个工作线程有自己的队列**。给某个线程派活，就是往它的队列里放一个任务。

每个工作线程执行的函数是 `WorkerLoop`，在同一个文件的第 223 行起。下面是它的骨架，第 227 到 246 行：

```cpp
    while (true) {
        if (iter == last_iter) {
            std::vector<FragmentTask *> dequeue_output;
            if (task_lists.empty()) {
                task_queue->DequeueBulk(dequeue_output);
            } else {
                task_queue->TryDequeueBulk(dequeue_output);
            }
            if (!dequeue_output.empty()) {
                task_lists.insert(task_lists.end(), dequeue_output.begin(), dequeue_output.end());
            }
            last_iter = task_lists.end();
        }
        if (iter == task_lists.end()) {
            iter = task_lists.begin();
        }
        auto *fragment_task = *iter;
        if (fragment_task->IsTerminator()) {
            break;
        }
```

运行在：工作线程。持有的锁：`DequeueBulk` 内部会加队列自己的锁，取完就放。

线程手里有一个本地列表 `task_lists`，是一个 `std::list`。它不停地做三件事：从自己的队列里取一批任务放进本地列表；从列表里拿一个任务执行；任务做完了就从列表里删掉，没做完就留着，下一轮再接着执行。

这里有两个取任务的函数，区别很关键。手里没有任务时调用 `DequeueBulk`，队列为空它就**等待**，线程睡眠，不占处理器。手里还有没做完的任务时调用 `TryDequeueBulk`，队列为空它**立刻返回**，线程继续做手里的活。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::thread(&TaskScheduler::WorkerLoop, this, 参数...)`：用成员函数创建线程。第一个实参是成员函数的地址，第二个是在哪个对象上调用它。 | [第 8 章](../08-concurrency/README.md)的线程一篇 |
| 阻塞队列：队列空了就等待。 | [第 8 章](../08-concurrency/README.md)的任务一篇，`queue.cpp` |
| `std::list`：链表容器，中间删除元素很便宜。`insert(位置, 起点, 终点)` 插入一段元素。 | 课程没有 `std::list` 的单独示例。迭代器的用法见[第 5 章第 2 篇](../05-standard/2-traversal.md)。 |
| `iter = task_lists.erase(iter)`：删除元素以后用返回值接着遍历。 | [第 5 章第 2 篇](../05-standard/2-traversal.md)的边遍历边删除 |
| `IsTerminator()`：一个特殊的「结束」任务，线程收到它就退出循环。 | [第 8 章](../08-concurrency/README.md)讲的关闭队列 |

**第一次读容易卡住的地方。** 一个任务怎么会「没做完」？一个扫描任务要处理很多个数据块，它每次被执行只处理一部分就返回，让同一个线程手里的其他任务也有机会执行。这样一条很慢的查询不会把线程独占到底，别的查询也能得到响应。这种「干一会儿就让出来」的做法叫协作式调度。

> 📝 **工程经验**：每个线程一个队列，而不是所有线程共用一个队列，原因是共用的队列是一个争用点：线程数越多，抢同一把锁的冲突越频繁，加线程反而不见快。每个线程有自己的队列以后，取任务几乎没有竞争。把线程固定在核心上（`ThreadUtil::pin`）是为了让一个线程始终用同一个核心的缓存，不被操作系统在核心之间搬来搬去。代价是要自己决定把任务派给谁，这次提交里的做法是派给当前负载最轻的线程，负载记在 `worker_workloads_` 里。

### 4.4 多个线程怎样分工：两个原子计数器

一条向量查询通常被拆成好几个任务，分给好几个工作线程。它们执行的是同一个算子 `PhysicalKnnScan`。那么谁处理哪一部分数据？`src/executor/operator/physical_scan/physical_knn_scan_impl.cpp` 第 548 到 550 行和第 595 行：

```cpp
    if (u64 block_column_idx =
            knn_scan_function_data->execute_block_scan_job_ ? knn_scan_shared_data->current_block_idx_++ : std::numeric_limits<u64>::max();
        block_column_idx < brute_task_n) {
```

```cpp
    } else if (u64 index_idx = knn_scan_shared_data->current_index_idx_++; index_idx < index_task_n) {
```

运行在：工作线程，多个线程同时执行这段代码。持有的锁：没有。

`knn_scan_shared_data` 是这条查询的所有任务**共享**的一个对象。里面有两个计数器，声明在 `src/function/table/knn_scan_data.cppm` 第 68、69 行：

```cpp
    std::atomic_uint64_t current_block_idx_{0};
    std::atomic_uint64_t current_index_idx_{0};
```

分工的办法非常简单：每个线程执行 `current_block_idx_++`，拿到一个编号，就去处理这个编号对应的数据块。因为计数器是原子的，两个线程不可能拿到同一个编号。拿到的编号超出范围，说明活已经被领完了。

数据分成两类，所以有两个计数器。还没有建索引的数据块用第 3 节的两层循环逐行扫描（代码里叫 brute force，暴力搜索）；已经建好索引的段走索引搜索。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::atomic_uint64_t`：`std::atomic<uint64_t>` 的别名。 | [第 8 章](../08-concurrency/README.md)的原子变量一篇，`counter.cpp` |
| 对原子变量写 `++`：原子地加一，并返回加之前的值。 | 同上。等价于 `fetch_add(1)`。 |
| `if (类型 变量 = 初值; 条件)`：带初始化的 `if`，这里拆成了三行。 | [第 2 章第 2 篇](../02-syntax/2-flow.md)的 `if_init.cpp` |
| `std::numeric_limits<u64>::max()`：`u64` 能表示的最大值，这里当作「没有领到」的标记。 | [Hector 导读](Hector.md)第 3.5 步见过。 |

这个手法你在 Hector 里见过一模一样的：`hnsw_impl.cpp` 第 214 行并行建图时，每个线程用 `next.fetch_add(1, ...)` 领取下一个要处理的点。

> 📝 **工程经验**：用一个原子计数器分活，比事先把数据平均切给每个线程要好。原因是每块数据的处理时间并不相同，事先切好的话，运气差的线程拿到一堆慢的块，别的线程早早干完却只能闲着。「谁有空谁来领下一块」能自动把负载摊平，而且只需要一个原子变量，不需要锁。

### 4.5 找到具体的索引类型：variant 加 visit

要搜索一个段的 HNSW 索引，先要知道这个索引是哪种类型。`src/storage/knn_index/knn_hnsw/hnsw_handler.cppm` 第 115 到 130 行：

```cpp
    template <typename DistanceT, typename LabelT, typename Filter = std::nullopt_t, bool WithLock = true>
    std::tuple<size_t, std::unique_ptr<DistanceT[]>, std::unique_ptr<LabelT[]>>
    SearchIndex(const auto &q, size_t k, const Filter &filter, const KnnSearchOption &option = {}) const {
        std::tuple<size_t, std::unique_ptr<DistanceT[]>, std::unique_ptr<LabelT[]>> res{};
        std::visit(
            [&](auto &&index) {
                using T = std::decay_t<decltype(index)>;
                if constexpr (!std::is_same_v<T, std::nullptr_t>) {
                    using IndexT = std::decay_t<decltype(*index)>;
                    using QueryVecType = typename IndexT::QueryVecType;
                    res = index->template KnnSearch<Filter, WithLock>(reinterpret_cast<QueryVecType>(q), k, filter, option);
                }
            },
            hnsw_);
        return res;
    }
```

运行在：工作线程。持有的锁：这个函数自己不加锁，是否加锁由模板参数 `WithLock` 传给下一层决定。

这十六行是第 6 章内容的一次总复习。成员 `hnsw_` 的类型叫 `AbstractHnsw`，定义在同一个文件的第 39 行，它是一个很长的 `std::variant`，把「元素类型」乘以「距离类型」乘以「是否压缩」的每一种 HNSW 索引都列了进去。`std::visit` 把当前实际装着的那一种取出来，交给 lambda。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| 模板头里的 `typename Filter = std::nullopt_t`、`bool WithLock = true`：带默认值的模板参数，第二个是非类型参数。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `fixed.cpp` |
| 返回类型 `std::tuple<个数, 距离数组, 标签数组>`：一次返回三样东西。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `tuple.cpp` |
| `std::unique_ptr<DistanceT[]>`：独占一个数组。 | [第 3 章第 3 篇](../03-memory/3-owner.md) |
| `std::visit(lambda, hnsw_)` | [第 6 章第 3 篇](../06-generic/3-values.md)的 `cell.cpp` |
| `[&](auto &&index)`：泛型 lambda。 | [第 6 章第 2 篇](../06-generic/2-advanced.md)的 `generic_lambda.cpp` |
| `std::decay_t<decltype(index)>` | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `decay.cpp`。Hector 的 `Compare` 里是同一句。 |
| `if constexpr (!std::is_same_v<T, std::nullptr_t>)`：编译期判断，排除「空」这一种情况。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `dispatch.cpp` |
| `typename IndexT::QueryVecType`：取出索引类型里定义的内嵌类型。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `dependent_name.cpp` |

**第一次读容易卡住的地方有两处。**

第一处，`index->template KnnSearch<Filter, WithLock>(...)` 中间那个孤零零的 `template` 是什么？它和 `typename` 是一对。`index` 的类型取决于模板参数，编译器读到 `index->KnnSearch<` 时，分不清这个小于号是模板实参的开头，还是「小于」比较。写上 `template` 就是告诉它「后面这个名字是成员模板，小于号是尖括号」。课程里没有这个写法的示例，记住它只在「依赖类型的对象后面调用成员模板」时出现就行。

第二处，`reinterpret_cast<QueryVecType>(q)` 把查询向量的指针强行当成这种索引需要的指针类型。[第 2 章第 1 篇](../02-syntax/1-values.md)的 `casts.cpp` 讲过，这是最危险的一种转换，编译器不做任何检查。这里敢用，是因为上层在分派时已经保证了查询向量的元素类型和索引一致。

> 📝 **工程经验**：这里为什么用 `variant` 而不用第 4 章的虚函数？索引是模板类，元素类型、距离类型都是模板参数，目的是让最内层的距离计算能被编译器内联。虚函数要求所有派生类有同一套函数签名，而不同元素类型的搜索函数签名并不相同。`variant` 加 `visit` 只在进入搜索时做一次类型判断，进去以后全是编译期就确定好的直接调用。代价是每新增一种索引类型，都要在那个很长的 `variant` 里加一行。

### 4.6 在图上搜索：KnnSearchInner

`src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` 第 312 到 328 行：

```cpp
    template <bool WithLock, FilterConcept<LabelType> Filter = std::nullopt_t, LogicalType ColumnLogicalType = LogicalType::kEmbedding>
    std::tuple<size_t, std::unique_ptr<DistanceType[]>, std::unique_ptr<SearchLayerReturnParam3T<ColumnLogicalType>[]>>
    KnnSearchInner(const QueryVecType &q, size_t k, const Filter &filter, const KnnSearchOption &option) const {
        size_t ef = option.ef_;
        if (ef == 0) {
            ef = k;
        }
        QueryType query = data_store_.MakeQuery(q);
        auto [max_layer, ep] = data_store_.GetEnterPoint();
        if (ep == -1) {
            return {0, nullptr, nullptr};
        }
        for (i32 cur_layer = max_layer; cur_layer > 0; --cur_layer) {
            ep = SearchLayerNearest<WithLock>(ep, query, kInvalidVertex, cur_layer);
        }
        return SearchLayerHelper<WithLock, Filter, ColumnLogicalType>(ep, query, 0, ef, filter);
    }
```

运行在：工作线程。

先忽略前两行吓人的模板头和返回类型，只看函数体。把它和 Hector 导读第 4.4 步的 `search` lambda 并排放：

| 步骤 | Hector | Infinity |
| --- | --- | --- |
| 取入口点 | `score(entry_)` | `auto [max_layer, ep] = data_store_.GetEnterPoint();` |
| 从最高层降到第 1 层，每层只找最近的一个点 | `for (int layer = max_level_; layer > 0; --layer)` 里调用 `SearchLayer(..., 1, all, ...)` | `for (i32 cur_layer = max_layer; cur_layer > 0; --cur_layer)` 里调用 `SearchLayerNearest` |
| 在第 0 层做宽度为 `ef` 的搜索，这一层才过滤 | `SearchLayer(score, entries, 0, ef, filter, visited)` | `SearchLayerHelper<...>(ep, query, 0, ef, filter)` |

两个工程由不同的人写成，函数体的骨架却几乎一样，因为它们实现的是同一个算法。**读懂一个，另一个就只剩下名字和模板参数的差别。** 这是先读 Hector 的回报。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `template <bool WithLock, ...>`：用一个编译期的布尔值决定搜索时加不加锁。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `fixed.cpp`，那一节的 📝 引用的就是这个文件。 |
| `FilterConcept<LabelType> Filter`：用概念约束模板参数。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `concept_define.cpp` |
| `auto [max_layer, ep] = ...;`：结构化绑定。 | [第 6 章第 3 篇](../06-generic/3-values.md)的 `bind_struct.cpp` |
| `return {0, nullptr, nullptr};`：花括号按返回类型构造一个元组。 | [第 6 章第 3 篇](../06-generic/3-values.md)的 `bind_struct.cpp` |

**第一次读容易卡住的地方。** `WithLock` 为什么要做成模板参数？已经写到磁盘、不再变化的索引，搜索时不需要加锁；还在内存里、一边搜索一边有新向量插入的索引，搜索时必须加锁。两种情况共用同一份搜索代码，用编译期的布尔值区分，不加锁的那个版本里连「判断要不要加锁」的指令都不存在。

### 4.7 发起查询的线程在哪里等结果

工作线程在忙的时候，发起查询的线程停在第 4.2 步最后一行的 `plan_fragment->GetResult()` 里。它最终等在 `src/scheduler/fragment_context.cppm` 第 70 到 73 行：

```cpp
    void Wait() {
        std::unique_lock<std::mutex> lk(locker_);
        cv_.wait(lk, [&] { return this->Check(); });
    }
```

运行在：发起查询的线程。持有的锁：`locker_`，等待期间由条件变量自动放开。

同一个类第 65 行的 `Check()` 是 `return all_task_n_ == 0;`。每个任务完成时把 `all_task_n_` 减一并通知条件变量。减到零，说明所有任务都做完了，等待的线程被唤醒，取回结果，返回给客户端。

这三行是条件变量最标准的用法：`unique_lock` 加锁，`wait` 的第二个参数是「什么条件成立才醒来」。对应[第 8 章](../08-concurrency/README.md)任务一篇的 `wakeup.cpp`。

对第 2 节的四行数据，客户端最后收到的就是 6 和 4。

<a id="write"></a>
## 5. 调用链二：一次 INSERT

Hector 的写入是「全局一把写锁，一个线程从头做到尾」。Infinity 允许很多个事务同时写入，于是同样的五件事（校验、写日志、同步、改内存、发布）被分给了好几个线程接力完成。读这一节时，请始终问自己：**现在是哪个线程在执行，它在等谁？**

```text
发起写入的线程                    日志线程                 下半部线程
───────────────                  ────────                 ──────────
5.1 进入引擎
5.2 数据暂存在事务私有的区域
5.3 提交的上半部：
    冲突检测，生成日志项
5.4 按时间戳顺序排队 ──────────▶ 5.5 取出一整批事务
    然后睡眠等待                     写文件，只同步一次
        ·                            交给下半部 ──────────▶ 5.6 把数据写进表
        ·                                                       更新索引
    被唤醒 ◀──────────────────────────────────────────── 5.7 唤醒上半部
    返回成功
```

事务提交被切成了「上半部」和「下半部」。上半部在发起写入的线程里，做到把日志交出去为止。下半部在日志落盘以后，由专门的线程把数据真正写进表里。

### 5.1 进入引擎：Infinity::Insert

`src/main/infinity_impl.cpp` 第 902 到 933 行。下面是开头和结尾，中间整理参数的部分省略了：

```cpp
QueryResult Infinity::Insert(const std::string &db_name, const std::string &table_name, std::vector<InsertRowExpr *> *&insert_rows) {
    DeferFn free_insert_rows([&]() {
        if (insert_rows != nullptr) {
            for (auto &insert_row : *insert_rows) {
                if (insert_row != nullptr) {
                    delete insert_row;
                    insert_row = nullptr;
                }
            }
            delete insert_rows;
            insert_rows = nullptr;
        }
    });
    std::unique_ptr<QueryContext> query_context_ptr;
    GET_QUERY_CONTEXT(GetQueryContext(), query_context_ptr);
    std::unique_ptr<InsertStatement> insert_statement = std::make_unique<InsertStatement>();
    // ……省略：填写库名、表名，把每一行转交给 insert_statement……
    QueryResult result = query_context_ptr->QueryStatement(insert_statement.get());
    return result;
```

运行在：发起写入的线程，也就是处理这个网络连接的线程。持有的锁：没有。

最后一句调用的 `QueryStatement` 就是第 4.1 步的那个函数。也就是说，**INSERT 和查询走的是同一条总流程**：都要生成计划、生成算子、交给调度器。区别只在于生成的算子不同，这里是 `PhysicalInsert`。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::vector<InsertRowExpr *> *&insert_rows`：指针的引用。函数可以把调用方手里的指针改成空。 | [第 3 章第 1 篇](../03-memory/1-address.md)的 `cursor.cpp` |
| `DeferFn 名字(lambda);`：一个对象，析构时执行这个 lambda。 | [第 4 章第 2 篇](../04-classes/2-lifetime.md)的 `file_guard.cpp` 是同一个思路。 |
| `delete insert_row;`：手动释放。 | [第 3 章第 2 篇](../03-memory/2-lifetime.md)的 `object_heap.cpp` |
| `GET_QUERY_CONTEXT(...)`：一个宏，定义在同一个文件第 83 行。 | [第 6 章第 4 篇](../06-generic/4-errors.md)的宏一节 |

**第一次读容易卡住的地方。** 课程一直在说不要手写 `delete`，这里为什么满屏都是？因为 `insert_rows` 来自解析器和网络层，那里的代码是工具生成的，或者要和 C 风格的接口打交道，只能用裸指针。`DeferFn` 的作用就是在边界上把裸指针管起来：不管这个函数从哪里返回、是否抛出异常，`free_insert_rows` 析构时都会把还没转交出去的行释放掉。`DeferFn` 类在 `src/common/utility/defer_op.cppm` 第 24 行，只有二十来行，是一个很好的 RAII 阅读材料。

`GET_QUERY_CONTEXT` 这个宏里藏着一个 `return`：拿不到查询上下文时，它让 `Infinity::Insert` 直接返回错误。看到全大写的名字，要想到这种可能。

### 5.2 数据先放在事务私有的区域

`PhysicalInsert` 算子把要插入的行整理成一个数据块，然后交给事务。`src/executor/operator/physical_insert_impl.cpp` 第 262、263 行：

```cpp
    NewTxn *new_txn = query_context->GetNewTxn();
    Status status = new_txn->Append(*table_info_, output_block);
```

`Append` 做完检查以后，把数据放在哪里？`src/storage/new_txn/new_txn_data_impl.cpp` 第 468 到 473 行：

```cpp
    // Put the data into local txn store
    if (base_txn_store_ != nullptr) {
        return Status::UnexpectedError("txn store is not null");
    }
    base_txn_store_ = std::make_shared<AppendTxnStore>();
    auto *append_txn_store = static_cast<AppendTxnStore *>(base_txn_store_.get());
```

运行在：发起写入的线程。INSERT 不需要并行，调度器让当前线程直接执行这个任务，没有交给工作线程。

注释写得很清楚：数据放进了事务**本地**的存储 `base_txn_store_`。这时表里还没有这些行，别的事务看不到它们。如果事务后来回滚，把这个本地存储丢掉就行，表不用做任何修改。

对照 Hector：Hector 的 `PrepareInsert` 只做校验，返回的那批行由调用方拿在手里。两边的道理相同，「日志落盘之前，不改动任何别人能看到的东西」。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `*table_info_`：对智能指针解引用，把对象按引用传下去。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的 `borrow.cpp` |
| `return Status::UnexpectedError("...");`：用工厂函数创建错误状态。 | [第 6 章第 4 篇](../06-generic/4-errors.md)的 `mini_status.cpp` |
| `std::make_shared<AppendTxnStore>()` 赋给基类的共享指针。 | [第 3 章第 3 篇](../03-memory/3-owner.md)；[第 4 章第 3 篇](../04-classes/3-polymorphism.md) |
| `static_cast<AppendTxnStore *>(基类指针)`：把基类指针转回派生类指针。 | [第 2 章第 1 篇](../02-syntax/1-values.md)的 `casts.cpp`。这里刚刚创建的就是这个类型，所以不需要 `dynamic_cast` 的运行时检查。 |

### 5.3 提交的上半部：交出日志，然后等待

算子执行完，`QueryStatementInternal` 调用事务的提交。`NewTxn::Commit` 很长，它先取一个提交时间戳，再做冲突检测，再把本地存储里的数据转成一条日志项。这里只读它的最后十行，`src/storage/new_txn/new_txn_impl.cpp` 第 2133 到 2143 行：

```cpp
    // Put wal entry to the manager in the same order as commit_ts.
    wal_entry_->txn_id_ = txn_context_ptr_->txn_id_;
    txn_mgr_->SendToWAL(this);

    // Wait until CommitTxnBottom is done.
    std::unique_lock<std::mutex> lk(commit_lock_);
    commit_cv_.wait(lk, [this] { return commit_bottom_done_; });
    PostCommit();
    SetTxnCommitted();
    return Status::OK();
}
```

运行在：发起写入的线程。持有的锁：这个事务自己的 `commit_lock_`，等待期间由条件变量放开。

两段注释把上半部的收尾说完了：把日志项交给事务管理器，然后等待，直到下半部做完。`commit_cv_.wait` 让这个线程睡下去，醒来的条件是 `commit_bottom_done_` 变成真。谁把它变成真？第 5.7 步揭晓。

冲突检测发现冲突时，`Commit` 会提前返回 `TxnConflict` 错误，这正是第 4.1 步那个 `do ... while` 循环要重试的情况。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `SendToWAL(this)`：把当前对象的地址交给别人。 | [第 4 章第 1 篇](../04-classes/1-data.md)的 `this_ref.cpp` |
| `cv.wait(锁, [this] { return 标志; })`：等一个成员变量变成真。 | [第 8 章](../08-concurrency/README.md)任务一篇的 `wakeup.cpp`；`[this]` 见[第 5 章第 4 篇](../05-standard/4-algorithm.md)的 `capture_this.cpp` |

### 5.4 为什么要排队：SendToWAL

`src/storage/new_txn/new_txn_manager_impl.cpp` 第 286 行起。前半段是检查，关键在第 310 到 319 行：

```cpp
        wait_conflict_ck_.at(commit_ts) = txn;
    }
    if (!wait_conflict_ck_.empty() && wait_conflict_ck_.begin()->second != nullptr) {
        std::vector<NewTxn *> txn_array;
        do {
            txn_array.push_back(wait_conflict_ck_.begin()->second);
            wait_conflict_ck_.erase(wait_conflict_ck_.begin());
        } while (!wait_conflict_ck_.empty() && wait_conflict_ck_.begin()->second != nullptr);
        wal_mgr_->SubmitTxn(txn_array);
    }
```

运行在：发起写入的线程。持有的锁：事务管理器的 `locker_`（第 297 行的 `std::lock_guard guard(locker_);`）。

`wait_conflict_ck_` 是一张 `std::map`，键是提交时间戳，值是事务指针（声明在 `new_txn_manager.cppm` 第 182 行，注释写着 `sorted by commit ts`）。每个事务在取得提交时间戳的那一刻，就在这张表里占了一个位置，值先填空指针。事务准备好日志以后，第一行把自己的指针填进去。

接下来的循环从表的最前面开始，只要队首的值不是空指针，就取出来、从表里删掉，直到遇到一个还是空指针的位置为止。

用一个例子来看。三个事务的提交时间戳是 10、11、12，其中 11 号最先准备好：

```text
11 号调用 SendToWAL 之后：   10: 空    11: 就绪   12: 空      队首是空，什么都不送
12 号调用 SendToWAL 之后：   10: 空    11: 就绪   12: 就绪    队首还是空，什么都不送
10 号调用 SendToWAL 之后：   10: 就绪  11: 就绪   12: 就绪    三个连续就绪，一起送走
```

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::map` 按键从小到大排列，`begin()` 是键最小的一项。 | [第 5 章第 3 篇](../05-standard/3-lookup.md) |
| `begin()->second`：迭代器指向一个键值对，`second` 是值。 | [第 5 章第 3 篇](../05-standard/3-lookup.md)的 `entry.cpp` |
| `.at(键) = 值`：键必须已经存在，否则抛异常。 | [第 5 章第 3 篇](../05-standard/3-lookup.md) |
| `std::lock_guard guard(locker_);`：省略了尖括号。 | [第 6 章第 1 篇](../06-generic/1-templates.md)的 `ctad.cpp` |

> 📝 **工程经验**：为什么非要按提交时间戳的顺序把事务送进日志，谁先好谁先写不行吗？原因在恢复。崩溃重启以后，数据库靠重放日志来重建状态，重放是按日志文件里的先后顺序进行的。如果 11 号事务在文件里排在 10 号前面，重放出来的先后就和当初真实的提交顺序不一致，两个事务改了同一行的话，最终留下的值可能是错的。让日志里的顺序严格等于提交时间戳的顺序，重放才能得到和崩溃前相同的结果。代价是快的事务要等前面慢的事务。

### 5.5 日志线程：一批事务只同步一次

`src/storage/wal/wal_manager_impl.cpp` 的 `WalManager::NewFlush` 是日志线程的主循环。开头在第 261 到 264 行：

```cpp
    std::deque<NewTxn *> txn_batch{};
    ClusterManager *cluster_manager = nullptr;
    while (running_.load()) {
        new_wait_flush_.DequeueBulk(txn_batch);
```

中间的循环把这一批事务的日志项逐个写进文件（第 322 行的 `entry->WriteAdv(ptr)` 编码，第 330 行的 `wal_handle_->Append(...)` 写文件）。然后是第 348 到 363 行，省略了主从复制的三行：

```cpp
        // Appends reach the kernel during the loop above, so this fsync makes the whole batch durable.
        // It syncs the current file; a mid-batch swap syncs the rotated one before renaming it away.
        Status status = wal_handle_->Sync();
        if (!status.ok()) {
            UnrecoverableError(fmt::format("Fail to sync wal file {}: {}", wal_path_, status.message()));
        }

        // Commit bottom
        for (const auto &txn : txn_batch) {
            bottom_executor_->Submit(txn);
            // TODO: if txn is checkpoint, swap WAL file
        }
```

运行在：日志线程，整个进程只有一个。

`DequeueBulk` 一次把队列里现有的**全部**事务取出来，队列为空就等待。这一批不管有 1 个还是 100 个事务，写完以后只调用**一次** `Sync()`。注释说的正是这件事：前面的写入已经到了操作系统，这一次同步让整批都持久化。这种做法叫**组提交**。

对照 Hector 导读第 3.6 步：Hector 每次写入同步一次。同步是最慢的一步，如果一次同步要 5 毫秒，Hector 每秒最多完成 200 次写入。Infinity 把同一时间到达的事务攒成一批，一次同步的时间里可以提交很多个事务。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `running_.load()`：读原子的布尔标志，用来通知线程退出。 | [第 8 章](../08-concurrency/README.md)的原子变量一篇 |
| `std::deque<NewTxn *>` | [第 5 章第 1 篇](../05-standard/1-containers.md)的 `deque.cpp` |
| `Sync()`：对应系统调用 `fsync`。 | [第 9 章](../09-storage/README.md)的预写日志一篇；Hector 导读第 3.6 步 |
| 同步失败调用 `UnrecoverableError`。 | 第 1.4 节 |

**第一次读容易卡住的地方。** 同步失败时两个工程的反应不同。Hector 进入失败态，拒绝后续写入但进程还活着；Infinity 直接当作不可恢复的错误。两者的共同点是都不会假装没事继续写，理由在 Hector 导读第 3.4 步的 📝 里讲过。

### 5.6 下半部：把数据真正写进表

日志已经持久，可以动表了。`src/storage/wal/bottom_executor_impl.cpp` 第 37 到 56 行是下半部线程执行的函数：

```cpp
        auto executor = [&, queue] {
            std::deque<NewTxn *> txns;
            while (true) {
                queue->DequeueBulk(txns);
                size_t txns_size = txns.size();
                for (size_t txn_idx = 0; txn_idx < txns_size; ++txn_idx) {
                    NewTxn *txn = txns[txn_idx];
                    if (txn == nullptr) {
                        // Stop signal
                        LOG_INFO("Stop a bottom executor");
                        return;
                    }
                    TxnState txn_state = txn->GetTxnState();
                    if (txn_state == TxnState::kCommitting) {
                        txn->CommitBottom();
                    }
                }
                txns.clear();
            }
        };
```

运行在：下半部线程，有若干个，每个线程有自己的队列。

这又是一个「从阻塞队列取一批，逐个处理」的循环，和第 4.3 步的工作线程、第 5.5 步的日志线程是同一个模子。这个模子在 Infinity 里随处可见，认熟它，读后台线程的代码就不费劲了。

`txn->CommitBottom()` 做真正的修改：按事先分配好的位置，把数据块拷进各个列的缓冲区；在块的版本信息里追加一条「提交时间戳、行数」的记录；更新表上的各个索引，其中 HNSW 索引会把新向量连进图里。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `[&, queue]`：默认按引用捕获，只有 `queue` 按值捕获。 | [第 5 章第 4 篇](../05-standard/4-algorithm.md)的捕获方式表 |
| `queue` 是 `std::shared_ptr`，按值捕获让 lambda 自己持有一份，队列不会在线程用完之前被销毁。 | [第 3 章第 3 篇](../03-memory/3-owner.md)的 `shared.cpp`；[第 8 章](../08-concurrency/README.md)讲的引用捕获的寿命 |
| 往队列里放一个空指针表示「该退出了」。 | [第 8 章](../08-concurrency/README.md)讲的关闭队列 |
| `std::thread(executor)`：用 lambda 创建线程（紧接着的第 57 行）。 | [第 8 章](../08-concurrency/README.md)的线程一篇 |

### 5.7 唤醒上半部

下半部做完以后，要把第 5.3 步睡着的那个线程叫醒。`src/storage/new_txn/new_txn_impl.cpp` 第 4611 到 4622 行：

```cpp
void NewTxn::NotifyTopHalf() {
    TxnState txn_state = GetTxnState();
    if (txn_state == TxnState::kCommitting) {
        // Try to commit rocksdb transaction
        txn_mgr_->CommitKVInstance(this);
    }
    // Notify the top half
    std::unique_lock<std::mutex> lk(commit_lock_);
    commit_bottom_done_ = true;
    commit_cv_.notify_one();
    LOG_TRACE(fmt::format("Transaction {} notify top half, commit ts {}.", TxnID(), CommitTS()));
}
```

运行在：下半部线程。持有的锁：后三行持有这个事务的 `commit_lock_`。

把最后几行和第 5.3 步的等待并排看，它们是一对：

| 发起写入的线程（第 5.3 步） | 下半部线程（这一步） |
| --- | --- |
| `std::unique_lock<std::mutex> lk(commit_lock_);` | `std::unique_lock<std::mutex> lk(commit_lock_);` |
| `commit_cv_.wait(lk, [this] { return commit_bottom_done_; });` | `commit_bottom_done_ = true;` |
| 被唤醒，继续执行 `PostCommit()` | `commit_cv_.notify_one();` |

等待的一方在锁里检查标志，通知的一方在同一把锁里修改标志再通知。这是条件变量的标准配对，[第 8 章](../08-concurrency/README.md)任务一篇的 `wakeup.cpp` 和 `promise.cpp` 演示的是同一件事。

发起写入的线程醒来以后把事务状态改成「已提交」，一路返回，客户端收到成功的回复。这时数据已经在日志里、在表里、在索引里。

注释里的 RocksDB 是一个第三方的键值存储库。Infinity 用它保存元数据，也就是「有哪些库、哪些表、每张表有哪些段」这类信息。

### 5.8 新行什么时候对查询可见

Hector 用一个原子的「已发布行数」划分可见性。Infinity 有很多事务同时进行，一个全局的数字不够用了：每个事务开始的时间不同，能看到的行也不同。它的做法是给每个数据块记一份「版本信息」。第 5.6 步的下半部在这里追加了一条「提交时间戳、行数」的记录。查询时用自己的开始时间戳去查。`src/storage/catalog/meta/block_version_impl.cpp` 第 90 到 100 行：

```cpp
i32 BlockVersion::GetRowCount(TxnTimeStamp begin_ts) const {
    // use binary search find the last create_field that has create_ts_ <= check_ts
    std::shared_lock<std::shared_mutex> lock(rw_mutex_);
    auto iter =
        std::upper_bound(created_.begin(), created_.end(), begin_ts, [](TxnTimeStamp ts, const CreateField &field) { return ts < field.create_ts_; });
    if (iter == created_.begin()) {
        return 0;
    }
    --iter;
    return iter->row_count_;
}
```

运行在：执行查询的工作线程。持有的锁：这个块的版本信息的读锁 `rw_mutex_`。

`created_` 是一个按时间戳从小到大排好的数组，每一项记着「到这个时间戳为止，这个块里有多少行」。假设它的内容是这样的：

```text
created_：  { 时间戳 10, 行数 3 }   { 时间戳 15, 行数 5 }   { 时间戳 22, 行数 8 }
```

一个开始时间戳为 18 的查询来问「我能看到几行」。`std::upper_bound` 找到第一个时间戳大于 18 的项，是第三项。往回退一格是第二项，答案是 5 行。时间戳 22 提交的那 3 行，对这个查询不可见，因为它们是在这个查询开始之后才提交的。

如果查询的开始时间戳是 8，比所有记录都早，`upper_bound` 返回的就是 `begin()`，函数返回 0，这个块对它来说是空的。

| 代码里的写法 | 课程里在哪里学过 |
| --- | --- |
| `std::upper_bound(起点, 终点, 值, 比较器)`：在有序序列里二分查找第一个「大于」给定值的位置。 | [第 5 章第 4 篇](../05-standard/4-algorithm.md)的 `lower_struct.cpp` 讲的是它的兄弟 `lower_bound` |
| 比较器的两个参数类型不同：一个是时间戳，一个是记录。 | 同上，`lower_struct.cpp` 里有同样的情况。 |
| `--iter;`、`iter->row_count_`：迭代器后退一格，再取成员。 | [第 5 章第 2 篇](../05-standard/2-traversal.md) |
| `std::shared_lock<std::shared_mutex>`：读锁。 | [第 8 章](../08-concurrency/README.md)的锁一篇，`rw.cpp` |

> 📝 **工程经验**：这种「每个查询只看到自己开始之前已经提交的数据」的机制叫多版本并发控制，简称 MVCC，[第 9 章](../09-storage/README.md)的事务一篇讲。它的好处是读和写互不阻塞：写入只管往 `created_` 的末尾追加新记录，从不修改旧记录；正在进行的查询拿着旧的时间戳，看到的始终是它开始时的那份数据。Hector 的「已发布行数」可以看作这个机制最简单的特例：只有一个写者，所以只需要记住最新的那一个数。

## 6. 线程总表

| 线程 | 有几个 | 在哪里创建 | 做什么 | 在哪里等待 |
| --- | --- | --- | --- | --- |
| 连接线程 | 每个网络连接一个 | 网络层 | 接收请求；生成计划；提交的上半部。 | 查询时等所有任务完成（第 4.7 步）；写入时等下半部完成（第 5.3 步）。 |
| 调度器的工作线程 | 每个处理器核心一个 | `task_scheduler_impl.cpp` 第 81 行 | 执行查询的任务。 | 自己的阻塞队列（第 4.3 步）。 |
| 日志线程 | 一个 | `wal_manager_impl.cpp` 第 91 行 | 把一批事务的日志写进文件并同步。 | 日志队列 `new_wait_flush_`（第 5.5 步）。 |
| 下半部线程 | 若干个 | `bottom_executor_impl.cpp` 第 57 行 | 把已经落盘的事务写进表和索引。 | 自己的阻塞队列（第 5.6 步）。 |

表里的路径省略了前面的目录。Infinity 实际的后台线程比这张表多，还有做检查点、合并小文件、清理旧数据的线程，这里只列出两条调用链经过的四种。

这四种线程之间全部通过「阻塞队列加条件变量」交接工作。所以读 Infinity 的并发代码，最要紧的是先把 `src/common/blocking_queue.cppm` 读熟。

## 7. 两个工程放在一起看

| 比较项 | Hector | Infinity |
| --- | --- | --- |
| 一次查询用几个线程 | 一个。 | 一个连接线程加多个工作线程。 |
| 写入之间怎样互斥 | 全局一把写锁，写入完全串行。 | 多个事务同时进行，提交时做冲突检测，冲突就重试。 |
| 日志多久同步一次 | 每次写入同步一次。 | 一批事务同步一次。 |
| 谁来改内存 | 写日志的那个线程接着改。 | 专门的下半部线程。 |
| 查询怎样确定能看到哪些行 | 读一次原子的「已发布行数」。 | 用事务的开始时间戳去查每个块的版本记录。 |
| 索引的多种类型怎样统一 | 虚函数。 | 模板加 `std::variant`。 |
| 错误怎样传到入口 | 返回 `absl::Status`，用宏逐层返回。 | 返回 `Status`，或者调用 `RecoverableError` 抛异常。 |

两边做的是同样的五件事，顺序也相同。Infinity 多出来的复杂度，几乎全部来自一个目标：**让更多的事情同时进行。**

## 8. 读完以后，试着回答

1. 看到 `import :txn_state;`，怎样找到它对应的文件？
2. 第 2 节的查询如果「先取最近的两行，再过滤」，会得到什么结果？错在哪里？
3. 第 4.4 步里，两个工作线程会不会领到同一个数据块？为什么？
4. 第 5.4 步里，时间戳为 11 的事务已经准备好了，为什么不能先把它送进日志？
5. 一个开始时间戳为 12 的查询，面对 `created_` 为「10 对应 3 行、15 对应 5 行」的块，能看到几行？
6. 组提交为什么能提高吞吐量？它让单个事务等待的时间变长了还是变短了？

前五题的答案都在对应的小节里。第六题没有标准答案：负载很轻时，一个事务到达以后可能要多等一会儿才凑成一批；负载很重时，它省掉了排队等待一次次单独同步的时间。想清楚这个取舍，就理解了为什么同样的问题在两个工程里有两种做法。
