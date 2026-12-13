# 第 6 章 第 4 篇　错误处理：异常、错误码与宏

[回到本章目录](README.md)

磁盘会满，文件会损坏，用户会把维度写成负数。数据库内核里处理错误的代码常常比干正事的代码还多。这一篇回答三个问题：C++ 有哪些报告错误的办法，真实工程为什么大多选择错误码，以及工程里那些全大写的宏展开以后到底是什么。

先看全貌。一个函数发现自己没法完成任务时，有三条路可走。

| 办法 | 怎样报告 | 调用方怎样知道 | 本篇哪里讲 |
| --- | --- | --- | --- |
| 异常 | `throw` 一个对象。 | 写 `try` 和 `catch`；不写的话异常继续往外层传。 | 前五节 |
| 错误码（状态对象） | 把成功或失败当作返回值交回去。 | 必须检查返回值。 | 中间三节 |
| 断言 | 条件不成立就让程序立刻终止。 | 不需要知道，程序已经停了。 | `assertion.cpp` 一节 |

## [怎样抛出异常，怎样按类型接住？](errors/throw_catch.cpp)

运行 `s06_throw_catch`。函数 `check_dim` 检查维度是否合理。

```cpp
int check_dim(int dim) {
    if (dim <= 0) throw std::invalid_argument("dim must be positive");
    if (dim > 4096) throw std::out_of_range("dim too large");
    return dim;
}

int main() {
    for (int dim : {8, 0, 9999}) {
        try {
            std::cout << check_dim(dim) << ' ';
        } catch (const std::invalid_argument& error) {
            std::cout << "invalid: " << error.what() << " | ";
        } catch (const std::exception& error) {
            std::cout << "other: " << error.what() << '\n';
        }
    }
}
```

1. `throw` 后面跟一个对象，这个对象叫**异常**。`std::invalid_argument` 和 `std::out_of_range` 是标准库在 `<stdexcept>` 里准备好的异常类型，构造时传入一段说明文字。
2. `throw` 一执行，这个函数剩下的语句就不再执行，也不会有返回值。
3. `try { ... }` 包住可能抛出异常的代码。后面跟一个或多个 `catch`。
4. 每个 `catch` 的圆括号里写它能接住的类型。程序**从上往下**找第一个类型对得上的 `catch`，进入它的花括号。`error.what()` 取出抛出时写的说明文字。
5. 标准库的异常类型都继承自 `std::exception`。第 4 章讲过，基类的引用可以指代派生类对象，所以第二个 `catch` 能接住所有标准异常，这里用它兜底。

三轮循环的经过：

| dim | `check_dim` 里发生了什么 | 进入哪里 | 打印 |
| --- | --- | --- | --- |
| 8 | 正常返回 8。 | 不进入任何 `catch`。 | `8 ` |
| 0 | 抛出 `invalid_argument`。 | 第一个 `catch`。 | `invalid: dim must be positive \| ` |
| 9999 | 抛出 `out_of_range`。 | 第一个对不上，进入第二个。 | `other: dim too large` |

预期输出：

```text
8 invalid: dim must be positive | other: dim too large
```

**改一处，先猜结果，再运行。** 把两个 `catch` 的先后顺序对调。编译器给出警告 `exception of type 'const std::invalid_argument &' will be caught by earlier handler`，输出变成两行 `8 other: dim must be positive` 和 `other: dim too large`。`std::exception` 排在前面就把所有异常都截走了，后面那个更具体的 `catch` 永远轮不到。所以 `catch` 要按「先具体、后笼统」的顺序排列。

`catch` 的形参请一律写成 `const 类型&`。按值接收会把异常对象复制一份，还会发生第 4 章讲过的对象切片，派生类的信息被切掉。

## [抛出异常之后，局部对象何时销毁？](values/unwind.cpp)

假设这次读取数据页失败了。`s06_unwind` 用 `throw std::runtime_error("caught")` 主动报告这个错误。程序停止沿着函数原来的顺序往下执行，转而寻找能处理这种异常的地方。

```cpp
struct Page {
    ~Page() { std::cout << "release "; }
};

void read_page() {
    Page page;
    throw std::runtime_error("caught");
}
```

在 `main` 中，`try` 包住可能出错的调用，后面的 `catch` 接住这种异常。为了回到那里，程序先离开 `read_page()`。局部对象 `page` 的析构函数随之执行，打印 `release`。然后 `catch` 里的 `error.what()` 才取出错误消息 `caught`。这就是输出 `release caught` 的顺序。

异常从抛出点一层层往外找 `catch`，沿途把每一层函数的局部对象依次销毁，这个过程叫**栈展开**。

```text
main            try { read_page(); } catch (...)    第三步：在这里找到匹配的 catch
  read_page     Page page;                          第二步：离开这一层，page 的析构函数执行
                throw std::runtime_error(...)       第一步：抛出
```

如果没有抛异常，哪个词会消失？暂时在 `throw` 那行开头加上 `//`，再运行一次。函数正常结束时依然会销毁局部对象，所以你还能看到 `release`。

> 📝 **工程经验**：栈展开只保证「局部对象的析构函数会执行」。所以在可能抛异常的代码里，文件、锁、内存这些资源一定要交给对象的析构函数去释放，也就是[第 4 章第 2 篇](../04-classes/2-lifetime.md)讲的 RAII，不能靠函数末尾手写一句释放。手写的那一句在异常发生时会被直接跳过，资源就漏了。`std::unique_ptr`、`std::vector`、第 8 章的 `std::lock_guard` 都是按这个思路设计的。

## [怎样定义自己的异常类型？](errors/own_exception.cpp)

标准库的异常类型只有十来种。工程里通常会定义自己的，好让 `catch` 能按「这是哪个模块的错误」来区分。运行 `s06_own_exception`。

```cpp
class StorageError : public std::exception {
public:
    explicit StorageError(std::string message) : message_(std::move(message)) {}
    const char* what() const noexcept override { return message_.c_str(); }

private:
    std::string message_;
};

[[noreturn]] void fail(const std::string& message) {
    throw StorageError("storage: " + message);
}

int read_page(int id) {
    if (id < 0) fail("bad page id");
    return id * 2;
}
```

1. 自己的异常类继承 `std::exception`，这样只认识 `std::exception` 的 `catch` 也能接住它。
2. 重写虚函数 `what()` 返回错误消息。这一行用到的 `const`、`noexcept`、`override` 都在第 4 章讲过：不修改对象、承诺不抛异常、明确表示重写基类的虚函数。
3. `fail` 把「抛出」这个动作包在一个普通函数里。`[[noreturn]]` 是一个属性，告诉编译器这个函数不会正常返回。
4. `read_page` 里的 `fail("bad page id");` 看起来是普通的函数调用，实际上会抛出异常，后面的 `return` 不会执行。

`main` 先读第 4 页，再读第 -1 页。预期输出：

```text
8 storage: bad page id
```

**改一处，先猜结果，再运行。** 把 `catch (const StorageError& error)` 改成 `catch (const std::exception& error)`，输出不变。基类引用接住了派生类异常，`what()` 是虚函数，调用到的仍然是 `StorageError` 的版本。

> 📝 **工程经验**：把 `throw` 包进函数是工程里的常见做法，原因是抛出之前往往还有固定的事要做，比如记日志、附上出错的文件名和行号，包起来就不用在每个出错点重复写。读代码时要因此多留一个心眼：**一个看起来普通的函数调用，可能是一条不归路。** Infinity 的 `src/common/utility/exception_impl.cpp` 第 55 行起的 `RecoverableError(Status status, ...)` 就是这样一个函数，它先把位置信息追加到消息里，写一条错误日志，最后 `throw RecoverableException(status);`。本篇末尾会带读它。

## [为什么只在入口处接异常？](errors/entry_catch.cpp)

异常和返回值最大的不同，是中间的函数什么都不用写。运行 `s06_entry_catch`。

```cpp
void check(int row) {
    if (row < 0) throw std::runtime_error("negative row");
}

void insert(int row) {
    check(row);
    std::cout << "insert " << row << ", ";
}

bool run(int row) {
    std::cout << "begin, ";
    try {
        insert(row);
        std::cout << "commit\n";
        return true;
    } catch (const std::exception& error) {
        std::cout << "rollback (" << error.what() << ")\n";
    } catch (...) {
        std::cout << "rollback (unknown)\n";
    }
    return false;
}
```

1. 最里层的 `check` 发现错误，抛出。
2. 中间层的 `insert` 没有写 `try`。异常会自己穿过它，`check(row);` 后面的打印不会执行。
3. 入口 `run` 代表「一次请求从这里开始」。所有错误都在这里统一处理：成功就提交，失败就回滚。
4. `catch (...)` 里的三个点是正式语法，表示接住任何类型的异常。它拿不到异常对象，所以放在最后兜底。

`main` 调用 `run(7)` 和 `run(-1)`。预期输出：

```text
begin, insert 7, commit
begin, rollback (negative row)
```

**改一处，先猜结果，再运行。** 把 `check` 里的 `throw std::runtime_error("negative row");` 改成 `throw 42;`。C++ 允许抛出任何类型的值，整数 42 不是 `std::exception`，第一个 `catch` 接不住，落到 `catch (...)`，第二行变成 `begin, rollback (unknown)`。这也说明了为什么自己的异常都应该继承 `std::exception`。

### 如果没有任何 catch 接住呢？

异常一路找到 `main` 外面还没有人接，程序会调用 `std::terminate` 直接终止。把一句 `throw std::runtime_error("nobody catches me");` 单独放进 `main`，本机的表现是：

```text
libc++abi: terminating due to uncaught exception of type std::runtime_error: nobody catches me
```

进程以退出码 134 结束。对一个数据库服务来说，这意味着所有正在执行的查询一起中断。所以服务程序都会在最外层放一道兜底的 `catch`。

> 📝 **工程经验**：`try` 应该放在「知道该怎么善后」的那一层，通常是一次请求或一条语句的入口，不要在每个函数里都包一层。原因是中间层接住异常以后往往不知道该怎么办，只能重新抛出或者吞掉，前者白写，后者会把错误藏起来。两个工程都是这样做的。Hector 的 `src/server/main.cpp` 第 108 行起，`main` 用 `try { ... return Run(); } catch (const std::exception &e) { ... } catch (...) { ... } return 1;` 兜住启动阶段的异常，打印原因后以退出码 1 结束。Infinity 的 `src/main/query_context_impl.cpp` 在执行一条查询的入口处，第 269 行起依次 `catch (RecoverableException &e)`、`catch (ParserException &e)`、`catch (UnrecoverableException &e)`，可恢复的错误回滚当前事务并把错误信息返回给客户端，服务继续运行。

## 读到一个函数，我怎样判断它会不会报告错误？

请先看返回类型和调用者的处理方式。同一个“没有结果”，在不同接口里可能有不同的含义。

| 场景 | 谁负责解释结果？ |
| --- | --- |
| 查询正常结束，只是没有一条记录符合条件。 | 返回 `std::vector<Hit>` 的接口可以交回空数组，调用者用 `empty()` 观察结果。 |
| 一个格子允许没有值。 | `std::optional<int>` 让调用者用 `has_value()` 判断，整数 0 仍然有效。 |
| 一个格子能装好几种类型。 | `std::variant` 记录当前装的是哪一种，类型的变化本身没有报告失败。 |
| 查找指定资源时还要告诉调用者失败的原因。 | 第 11 章的 [lookup](../11-frameworks/rpc/status.cpp) 用 `absl::StatusOr<int>` 交回一个编号或一份错误状态。下面两节先亲手写一个简化版。 |
| 读页函数抛出异常。 | 原先的调用顺序被打断，程序寻找匹配的 catch。在前面的 `unwind.cpp` 里，main 接住了异常。 |

异常有一个麻烦：**从函数声明上看不出它会不会抛。** `int read_page(int id);` 这行声明没有任何地方告诉你它可能一去不回。于是很多工程选择另一条路，把错误放进返回值，让它出现在声明里。

## [不用异常时怎样报告错误？](errors/mini_status.cpp)

最朴素的办法是返回一个整数错误码，0 表示成功。它的缺点是只有一个数字，带不了说明文字。工程里通常把「错误码加消息」包成一个类，习惯上叫 `Status`。运行 `s06_mini_status`。

```cpp
enum class Code { Ok, NotFound };

class Status {
public:
    static Status OK() { return {}; }
    static Status NotFound(std::string message) { return {Code::NotFound, std::move(message)}; }

    [[nodiscard]] bool ok() const { return code_ == Code::Ok; }
    const std::string& message() const { return message_; }

private:
    Status() = default;
    Status(Code code, std::string message) : code_(code), message_(std::move(message)) {}

    Code code_{Code::Ok};
    std::string message_;
};

Status drop_table(const std::string& name) {
    if (name != "books") return Status::NotFound("no table " + name);
    return Status::OK();
}
```

1. `enum class Code` 列出全部错误种类，[第 2 章](../02-syntax/2-flow.md)讲过这种带作用域的枚举。
2. `Status` 有两个成员：错误码和消息。
3. 两个构造函数都放在 `private` 里，外面不能直接创建 `Status`，只能通过 `Status::OK()`、`Status::NotFound(...)` 这样的静态函数。这种函数叫**工厂函数**，好处是每个出错点读起来像一句话：`return Status::NotFound("no table cats");`。
4. `return {};` 和 `return {Code::NotFound, std::move(message)};` 里的花括号按返回类型 `Status` 调用对应的构造函数。
5. `ok()` 前面的 `[[nodiscard]]` 在[第 2 章](../02-syntax/3-functions.md)讲过：调用了却不看结果，编译器会警告。

`main` 先删除存在的表 `books`，再删除不存在的表 `cats`。预期输出：

```text
1 0 no table cats
```

**改一处，读两次报错。** 在 `main` 里单独写一句 `drop_table("cats").ok();`，不使用它的结果，编译器警告 `ignoring return value of function declared with 'nodiscard' attribute`。再写一句 `Status other;`，报错 `calling a private constructor of class 'Status'`。

> 📝 **工程经验**：这个小例子的每一处设计都能在 Infinity 的 `src/common/status.cppm` 里找到原型：`export enum class ErrorCode : long` 列出全部错误码，`class Status` 里有 `static Status OK() { return {}; }` 和一百多个像 `static Status InvalidTimeInfo(...)` 这样的工厂函数，`[[nodiscard]] bool ok() const` 判断成败。把每种错误做成一个工厂函数，是为了让错误码和消息的格式只在一个地方定义，全工程几千个出错点写出来的消息才会一致，运维的人才能按错误码查文档。

## [怎样同时返回结果或者错误？](errors/status_or.cpp)

`drop_table` 成功时没有东西要返回。更多的函数成功时要交回一个值。上一篇用 `variant` 做过「结果或错误」，这里换成工程里更常见的形状，起名 `StatusOr<T>`，并且看错误怎样一层层往上交。运行 `s06_status_or`。

```cpp
template<class T>
class StatusOr {
public:
    StatusOr(T value) : value_(std::move(value)) {}
    StatusOr(Status status) : status_(std::move(status)) {}
    bool ok() const { return value_.has_value(); }
    const Status& status() const { return status_; }
    T& operator*() { return *value_; }

private:
    std::optional<T> value_;
    Status status_;
};

StatusOr<int> parse_dim(const std::string& text) {
    if (text.empty()) return Status{"empty dim"};
    return std::stoi(text);
}

StatusOr<int> buffer_bytes(const std::string& text) {
    StatusOr<int> dim = parse_dim(text);
    if (!dim.ok()) return dim.status();
    return *dim * 4;
}
```

这个例子里的 `Status` 更简单，只有一条消息，空字符串表示成功。

1. `StatusOr<T>` 是一个类模板，里面有一个 `std::optional<T>` 和一个 `Status`。这一个类把本章前三篇的内容都用上了。
2. 两个构造函数分别从一个值、从一个错误状态创建对象。它们没有写 `explicit`，所以 `return std::stoi(text);` 和 `return Status{"empty dim"};` 都能自动转换成 `StatusOr<int>`。
3. `ok()` 问成功没有，`status()` 取错误，`operator*` 让你用星号取值，用法和 `optional` 一致。
4. `buffer_bytes` 调用 `parse_dim`，然后是关键的两行：**下层失败，就把它的错误原样交给上层，自己不再往下做；下层成功，取出值继续算。**

预期输出：

```text
1 32 0 empty dim
```

`"8"` 解析成功，8 乘 4 得 32。空字符串在 `parse_dim` 里失败，错误经过 `buffer_bytes` 交到了 `main`。

和上一节的异常对比：异常会自己穿过中间层，错误码要靠中间层的每个函数亲手写一句 `if (!x.ok()) return x.status();` 往上递。一个函数调用五个下层函数，就要写五遍。本篇后半段的宏就是为了少写这句话而发明的。

> 📝 **工程经验**：带初始化的 `if` 在这里特别顺手，它把「调用、存下状态、检查」写在一行，而且状态变量出了这个 `if` 就消失，不会和下一次检查的变量重名。Hector 的 `src/core/engine_impl.cpp` 第 110 行就是 `if (absl::Status s = ReplayRecord(record); !s.ok())`。

## [断言和错误码各管哪一类错误？](errors/assertion.cpp)

到这里一直在处理「外面的世界出了问题」：用户输入不对，文件不存在。还有另一类错误：**代码自己写错了。** 例如一个内部函数的下标，只要调用它的代码没有缺陷就绝不会越界。运行 `s06_assertion`。

```cpp
int at(const int* data, int size, int index) {
    assert(index >= 0 && index < size);
    return data[index];
}
```

`assert(条件)` 来自 `<cassert>`，叫**断言**。条件成立时什么都不做，预期输出是 `4`。

**改一处，看程序怎样终止。** 把 `main` 最后一行 `at(rows, 3, 5);` 前面的 `//` 去掉再运行。程序立刻终止，退出码 134，并打印：

```text
Assertion failed: (index >= 0 && index < size), function at, file ...assertion.cpp, line 7.
```

条件原文、函数名、文件名、行号都报告了出来。条件原文是怎样变成文字的？`assert` 是一个宏，用到了后面要讲的井号。

`assert` 还有一个特点：编译时加上 `-DNDEBUG`（CMake 的 Release 构建类型，默认编译参数是 `-O3 -DNDEBUG`，其中就带着它），所有 `assert` 整个消失，不产生任何代码。所以它只在开发和测试阶段把关，不拖慢正式版本。也正因为如此，**绝不能用它检查用户输入**：正式版本里检查没了，错误的输入就长驱直入。

| 错误的来源 | 例子 | 用什么 |
| --- | --- | --- |
| 外部：输入、文件、网络、磁盘。无论代码写得多好都可能发生。 | 用户给的维度是 0；文件不存在。 | 错误码或者异常，必须告诉调用方。 |
| 内部：只有代码写错了才会发生。 | 内部函数收到越界的下标；`switch` 走到了不可能的分支。 | 断言。尽早终止，把现场留给开发者。 |
| 编译期就能判断的。 | 结构体大小不对；类型不能逐字节复制。 | 第 1 篇的 `static_assert`。 |

> 📝 **工程经验**：真实工程很少二选一，常见的是「异常和错误码各管一段」。Hector 的做法是核心逻辑一律返回 `absl::Status` 或 `absl::StatusOr<T>`，异常只在 `main` 兜底，因为状态对象出现在函数签名里，调用方不可能不知道，开销也可预期。Infinity 把错误分成两类并用两个函数来报告（`src/common/utility/exception.cppm`）：`RecoverableError` 对应外部原因造成的错误，回滚当前事务以后服务继续运行；`UnrecoverableError` 对应「代码写错了才会走到」的情况，相当于一条在正式版本里也生效的断言。读一个新工程时，先弄清它在这个问题上的约定，再去读具体函数。

## 宏：编译之前的文字替换

用错误码的工程里到处是 `HECTOR_RETURN_IF_ERROR(...)` 这样全大写的名字。它们是**宏**。要读懂它们，先要知道宏和函数的根本区别。

C++ 源文件在交给编译器之前，先要经过一道叫**预处理**的工序。预处理器只做文字层面的事：把 `#include` 换成头文件的全部内容，把宏的名字换成它的定义。它不懂类型，不懂作用域，不懂运算优先级，只认文字。

```text
你写的源文件          预处理器               编译器看到的文字          编译
  #include、宏   ──────────────▶   没有 # 开头的行、没有宏   ──────────────▶   目标文件
```

所以读宏的办法也只有一个：**把它换回展开以后的普通代码。** 下面每一个宏都会给出展开后的样子，而且会教你让编译器把展开结果打印出来。

### [为什么两个名字能拼成一个变量名？](values/macro.cpp)

`s06_macro` 读取了 `row_id`，你却只能找到 `int JOIN(row_, id) = 9;`。这个变量在哪里声明的？

```cpp
#define JOIN_INNER(a, b) a##b
#define JOIN(a, b) JOIN_INNER(a, b)

int main() {
    int JOIN(row_, id) = 9;
    std::cout << row_id << '\n';
}
```

代码顶部的 `#define` 定义了宏。预处理器在正式编译前展开宏，内层宏里的两个井号 `##` 把 `row_` 和 `id` 拼起来。编译器看到的声明就是 `int row_id = 9;`，所以程序打印 `9`。外层宏还会先展开参数，方便把 `__LINE__` 这样的名字换成当前源文件行号，再交给内层拼接。为什么非要两层，后面的 `assign_or_return.cpp` 会用到，那时再细说。

### 用 clang++ -E 亲眼看展开结果

不用猜，可以让编译器只做预处理、把结果打印出来。在 CLion 底部打开「终端」，先进入本章目录，再执行下面的命令。

```bash
cd 06-generic
clang++ -std=c++20 -E -P values/macro.cpp | tail -n 4
```

- `-E` 的意思是「只做预处理，不编译」。
- `-P` 去掉输出里用来标记行号的辅助行，读起来干净一些。
- 竖线后面的 `tail -n 4` 只显示最后 4 行。为什么需要它？因为 `#include <iostream>` 会被换成头文件的全部内容，本机上完整输出有八万多行，你自己写的代码在最末尾。

本机的输出是：

```cpp
int main() {
    int row_id = 9;
    std::cout << row_id << '\n';
}
```

`#define` 那两行不见了，`JOIN(row_, id)` 变成了 `row_id`。这就是编译器真正看到的代码。本篇后面每个宏都请用这条命令看一遍，把文件名和行数换一下就行。

### [带参数的宏为什么要加那么多括号？](errors/macro_fn.cpp)

带参数的宏看起来像函数，但它做的是文字替换。运行 `s06_macro_fn`。

```cpp
#define SQUARE_BAD(x) x * x
#define SQUARE(x) ((x) * (x))

std::cout << SQUARE_BAD(1 + 2) << ' ';
std::cout << SQUARE(1 + 2) << '\n';
```

用 `clang++ -std=c++20 -E -P errors/macro_fn.cpp | tail -n 4` 看展开结果：

```cpp
int main() {
    std::cout << 1 + 2 * 1 + 2 << ' ';
    std::cout << ((1 + 2) * (1 + 2)) << '\n';
}
```

第一行的毛病一目了然：`1 + 2` 被原封不动贴了两次，乘法先算，结果是 1 + 2 + 2 = 5，而不是 9。预期输出是 `5 9`。

所以写宏有一条铁律：**每个参数加一层括号，整个宏体再加一层括号。** 即便如此仍有隐患：`SQUARE(i++)` 会展开成 `((i++) * (i++))`，`i` 被加了两次。函数没有这些问题，因为函数的实参只求值一次。

> 📝 **工程经验**：现代 C++ 的原则是「能不用宏就不用」。常量用 `constexpr`，小函数用 `inline` 函数或模板，它们有类型检查、守作用域、调试器里能单步。宏只剩下几件函数做不到的事：把参数变成文字（下一节的 `#`）、拼出新的名字（`##`）、往调用处塞进一个 `return`（再下一节）、获取调用处的文件名和行号，以及第 7 章要讲的头文件保护和条件编译。读工程代码时看到一个宏，可以先问一句「它在做上面哪一件事」。

### [一个井号做什么？](errors/stringify.cpp)

两个井号是拼接。单个井号把参数**原样变成一段带双引号的文字**。运行 `s06_stringify`。

```cpp
#define SHOW(expr) std::cout << #expr << " = " << (expr) << '\n'

int rows{3};
SHOW(rows * 2);
SHOW(rows > 5);
```

`SHOW(rows * 2);` 展开以后是：

```cpp
std::cout << "rows * 2" << " = " << (rows * 2) << '\n';
```

同一个参数用了两次：`#expr` 变成文字 `"rows * 2"` 用来打印，`(expr)` 仍是代码用来计算。函数做不到这一点，函数拿到的只是算好的 6，不知道调用方写的式子长什么样。预期输出：

```text
rows * 2 = 6
rows > 5 = 0
```

上一节的 `assert` 能把条件原文打印出来，用的就是这个井号。各种测试框架里的 `EXPECT_EQ(a, b)` 在失败时能告诉你 `a` 和 `b` 的原文，也是同一个道理，第 10 章会用到。

### [多行宏为什么包一层 do { } while (false)？](errors/macro_block.cpp)

宏的定义必须写在一行里。内容太长时，在行尾加一个反斜杠 `\`，表示「这一行还没完，接着看下一行」。反斜杠必须是这一行的最后一个字符，后面不要再跟空格。

多行宏有一个著名的陷阱。运行 `s06_macro_block`。

```cpp
#define PRINT_TWICE_BAD(text)  \
    std::cout << text << ' ';  \
    std::cout << text << ' '

#define PRINT_TWICE(text)          \
    do {                           \
        std::cout << text << ' ';  \
        std::cout << text << ' ';  \
    } while (false)

bool verbose{false};
if (verbose) PRINT_TWICE_BAD("bad");
if (verbose) PRINT_TWICE("good");
else std::cout << "quiet";
```

`verbose` 是假，按理说什么都不该打印，可是输出里有一个 `bad`：

```text
bad quiet
```

把两个 `if` 展开就明白了。

```cpp
if (verbose) std::cout << "bad" << ' '; std::cout << "bad" << ' ';

if (verbose) do { std::cout << "good" << ' '; std::cout << "good" << ' '; } while (false);
else std::cout << "quiet";
```

第一行：不带花括号的 `if` 只管紧跟着的**一条**语句。宏展开成了两条，第二条不归 `if` 管，无条件执行。第二行：`do { ... } while (false)` 是一个只执行一次的循环，它在语法上是**一条**语句，`if` 管得住，后面还能正常接 `else`。

为什么不直接用一对花括号 `{ ... }` 包起来？因为调用宏的人习惯在后面写分号。`if (x) { ... }; else ...` 里那个多出来的分号会把 `if` 结束掉，`else` 就成了孤儿，编译失败。`do { ... } while (false)` 恰好需要一个分号来收尾，和调用处的写法严丝合缝。

**改一处，先猜结果，再运行。** 把 `verbose` 改成 `true`，输出变成 `bad bad good good `，两个宏都打印两次，看不出差别。可见这个缺陷只在条件为假时才暴露，所以特别隐蔽。再把第二个 `if` 里的 `PRINT_TWICE` 换成 `PRINT_TWICE_BAD` 并保留 `else`，编译失败，报错 `expected expression`：两条语句把 `if` 和 `else` 隔开了。

## [「出错就提前返回」的宏展开后是什么？](errors/return_if_error.cpp)

现在回到错误码。前面说过，用错误码的代码里到处是「调用、检查、失败就返回」这三步。把它做成宏，一行就能写完。运行 `s06_return_if_error`。

```cpp
#define RETURN_IF_ERROR(expr)              \
    do {                                   \
        Status status_ = (expr);           \
        if (!status_.ok()) return status_; \
    } while (false)

Status insert_with_macro(int row) {
    RETURN_IF_ERROR(check(row));
    std::cout << "insert" << row << ' ';
    return Status{};
}
```

这个宏把前面三节的知识都用上了：反斜杠续行，`do { } while (false)` 包成一条语句，参数 `(expr)` 加了括号。执行 `clang++ -std=c++20 -E -P errors/return_if_error.cpp | tail -n 17`，输出的前五行就是展开以后的函数：

```cpp
Status insert_with_macro(int row) {
    do { Status status_ = (check(row)); if (!status_.ok()) return status_; } while (false);
    std::cout << "insert" << row << ' ';
    return Status{};
}
```

预处理器把宏展开在了一行里。示例文件里的 `insert_expanded` 是把它重新排版以后的样子，两个函数做的事情完全相同：

```cpp
Status insert_expanded(int row) {
    do {
        Status status_ = (check(row));
        if (!status_.ok()) return status_;
    } while (false);
    std::cout << "insert" << row << ' ';
    return Status{};
}
```

预期输出：

```text
insert7 1 negative row | insert7 1 negative row
```

竖线两边一模一样，说明宏版本和手工展开的版本行为一致。行号 7 插入成功，行号 -1 在检查时失败，`insert` 那句打印没有执行。

这里有两件事值得停下来想一想。

**第一，这件事为什么只有宏能做？** 关键在那个 `return`。如果把这三步写成一个函数，函数里的 `return` 只能从那个函数自己返回，没法让调用它的 `insert_with_macro` 返回。宏是文字替换，`return` 被直接贴进了调用处的函数体，所以能让外层函数返回。

**第二，这个宏藏着一个 `return`。** 读代码时看到 `RETURN_IF_ERROR(...)`，要立刻意识到「函数可能在这一行结束」。它后面的代码不一定会执行。

**改一处，读一次报错。** 写一个返回类型是 `void` 的函数，在里面使用 `RETURN_IF_ERROR(check(1));`。编译失败，报错 `void function 'run' should not return a value`（`run` 是我起的函数名）。报错说的是 `return`，可你的代码里看不到 `return`。遇到这种「报错和眼前的代码对不上」的情况，就该想到去看宏的展开结果。这个宏只能用在返回 `Status` 的函数里。

## [「成功就赋值，失败就返回」的宏展开后是什么？](errors/assign_or_return.cpp)

函数成功时要交回一个值，调用方就得写三步：存下结果，失败就返回，成功就取出值。运行 `s06_assign_or_return`，它把这三步也做成了宏。

```cpp
#define CONCAT_INNER(a, b) a##b
#define CONCAT(a, b) CONCAT_INNER(a, b)

#define ASSIGN_OR_RETURN_IMPL(temp, lhs, expr) \
    auto temp = (expr);                        \
    if (!temp.ok()) return temp.status();      \
    lhs = *temp

#define ASSIGN_OR_RETURN(lhs, expr) ASSIGN_OR_RETURN_IMPL(CONCAT(result_, __LINE__), lhs, expr)

Status with_macro(int raw) {
    ASSIGN_OR_RETURN(const int dim, parse_dim(raw));
    std::cout << "dim" << dim << ' ';
    return Status{};
}
```

这是全章最绕的一段，分四步读。

1. **调用处。** `ASSIGN_OR_RETURN(const int dim, parse_dim(raw));` 有两个参数。第一个参数 `lhs` 是 `const int dim`，一个变量声明；第二个参数 `expr` 是一次函数调用。
2. **外层宏。** `ASSIGN_OR_RETURN` 自己不干活，它调用 `ASSIGN_OR_RETURN_IMPL`，多传了一个参数 `CONCAT(result_, __LINE__)`。`__LINE__` 是预处理器内置的名字，代表当前行号。这次宏写在第 35 行，所以拼出来的名字是 `result_35`。
3. **内层宏。** `ASSIGN_OR_RETURN_IMPL` 展开成三条语句，把 `temp` 换成 `result_35`，`lhs` 换成 `const int dim`，`expr` 换成 `parse_dim(raw)`。
4. **拼接为什么要两层？** `##` 有个怪脾气：它直接把两边的文字粘起来，不会先展开参数。如果只写一层 `result_##__LINE__`，得到的是 `result___LINE__` 这个名字。多套一层 `CONCAT`，`__LINE__` 作为参数传进去时先被换成 35，内层再粘，才得到 `result_35`。

用 `clang++ -std=c++20 -E -P errors/assign_or_return.cpp | tail -n 16` 看，函数体的第一行展开成了：

```cpp
auto result_35 = (parse_dim(raw)); if (!result_35.ok()) return result_35.status(); const int dim = *result_35;
```

重新排版就是示例里的 `expanded` 函数：

```cpp
Status expanded(int raw) {
    auto result_35 = (parse_dim(raw));
    if (!result_35.ok()) return result_35.status();
    const int dim = *result_35;
    std::cout << "dim" << dim << ' ';
    return Status{};
}
```

预期输出：

```text
dim8 1 bad dim | dim8 1 bad dim
```

为什么要用行号给临时变量起名？因为同一个函数里常常要连用好几次这个宏，如果临时变量都叫同一个名字就重定义了。行号各不相同，名字也就各不相同。

这个宏为什么没有包 `do { } while (false)`？因为它的第三条语句声明了变量 `dim`，后面的代码还要用。包进花括号的话，`dim` 一出花括号就消失了。代价是它确实展开成了三条语句，于是带着上一节讲的那个陷阱。

**改一处，读两次报错。** 这两个实验正好对应它的两条使用限制。

- 把两次调用写在**同一行**：`ASSIGN_OR_RETURN(const int a, parse_dim(raw)); ASSIGN_OR_RETURN(const int b, parse_dim(raw));`。报错 `redefinition of 'result_35'`，两次的行号相同，临时变量重名了。
- 把它放进不带花括号的 `if`：`if (raw > 0) ASSIGN_OR_RETURN(const int dim, parse_dim(raw));`。报错 `use of undeclared identifier 'result_35'`。只有第一条语句归 `if` 管，`result_35` 的作用域到那条语句为止，后两条语句找不到它。

## 带读：Hector 的两个状态宏

打开 Hector 的 `src/common/status.h`。整个文件只有 36 行，现在每一行你都读得懂了。

第 1、2 行和最后一行的 `#ifndef`、`#define`、`#endif` 是头文件保护，第 7 章讲。第 11 行起是第一个宏：

```cpp
#define HECTOR_RETURN_IF_ERROR(expr)                                    \
    do {                                                                \
        if (::absl::Status hector_status_ = (expr); !hector_status_.ok()) { \
            return hector_status_;                                      \
        }                                                               \
    } while (false)
```

和课程里的 `RETURN_IF_ERROR` 对照：`do { } while (false)` 的外壳相同；里面用了带初始化的 `if`，把「存下状态」和「检查」写在一行；`Status` 换成了 Abseil 库的 `::absl::Status`，最前面的 `::` 表示从全局命名空间找起，防止调用处恰好有一个同名的局部命名空间。

第 21 行起是第二个宏和它的两个帮手：

```cpp
#define HECTOR_ASSIGN_OR_RETURN(lhs, expr) HECTOR_ASSIGN_OR_RETURN_IMPL_(HECTOR_STATUS_CONCAT_(hector_statusor_, __LINE__), lhs, expr)

#define HECTOR_ASSIGN_OR_RETURN_IMPL_(statusor, lhs, expr) \
    auto statusor = (expr);                                \
    if (!statusor.ok()) {                                  \
        return std::move(statusor).status();               \
    }                                                      \
    lhs = *std::move(statusor)

#define HECTOR_STATUS_CONCAT_INNER_(a, b) a##b
#define HECTOR_STATUS_CONCAT_(a, b) HECTOR_STATUS_CONCAT_INNER_(a, b)
```

结构和课程里的 `ASSIGN_OR_RETURN` 逐行对应：外层宏用行号拼出临时变量名 `hector_statusor_行号`，内层宏展开成三条语句，最下面是两层拼接。多出来的只有 `std::move`：结果对象马上就不用了，把里面的状态和值移动出来，省一次复制。`*std::move(statusor)` 读作「把 `statusor` 当成右值，再用星号取出里面的值」。

宏上方的注释写着「宏展开为多条语句，不能用在不带花括号的 if/else 分支里」，这正是你刚才亲手试出来的第二条限制。

再看两处用法。`src/core/snapshot_impl.cpp` 第 24 行：

```cpp
HECTOR_RETURN_IF_ERROR(CheckWritable());
```

把它在脑子里展开：调用 `CheckWritable()`，如果返回的状态不是成功，当前函数立刻带着这个状态返回。`src/core/engine_impl.cpp` 第 108 行：

```cpp
HECTOR_ASSIGN_OR_RETURN(const Lsn base, wal_->LoadSnapshot([this](ByteReader &in) { return LoadCatalog(in); }));
```

这一行很长，按宏的两个参数切开读。第一个参数是 `const Lsn base`，要声明的变量。第二个参数是 `wal_->LoadSnapshot(...)` 这次调用，它的实参是一个捕获了 `this` 的 lambda（[第 5 章第 4 篇](../05-standard/4-algorithm.md)讲过 `[this]`）。展开以后的意思是：加载快照；失败就返回错误；成功就把得到的日志序号存进 `base`。

> 📝 **工程经验**：Hector 给宏名加 `HECTOR_` 前缀并且全部大写，原因是宏不守命名空间。一个叫 `RETURN_IF_ERROR` 的宏会和任何第三方库里的同名宏打架，后定义的悄悄覆盖先定义的。全大写则是在提醒读代码的人「这不是函数，里面可能藏着 `return`」。帮手宏的名字以下划线结尾（`..._IMPL_`、`..._CONCAT_`），表示它们是内部实现，别的文件不应该直接用。

## 带读：Infinity 的 RecoverableError 与 UnrecoverableError

Infinity 走的是另一条路：用状态对象描述错误，用异常把它送到入口。打开 `src/common/utility/exception.cppm`，第 37 行起：

```cpp
export class RecoverableException : public std::exception {
public:
    explicit RecoverableException(Status status) : status_(std::move(status)) {}
    [[nodiscard]] inline const char *what() const noexcept override { return status_.message(); }
    ...
private:
    Status status_;
};
```

它和课程里的 `StorageError` 是同一个形状：继承 `std::exception`，重写 `what()`。区别是成员不是一个字符串，而是一个完整的 `Status`，所以入口处既能拿到消息，也能拿到错误码。开头的 `export` 是 C++20 模块的关键字，第 7 章讲。

同一个文件稍后声明了负责抛出的函数：

```cpp
export void RecoverableError(Status status,
                             const char *file_name = std::source_location::current().file_name(),
                             u32 line = std::source_location::current().line());
```

后两个形参带默认参数（[第 2 章](../02-syntax/3-functions.md)讲过）。`std::source_location::current()` 是 C++20 提供的函数，写在默认参数里时，得到的是**调用处**的文件名和行号。从前要拿到调用处的位置只能靠宏和 `__LINE__`，现在普通函数也能做到，这是「宏能做的事越来越少」的一个实例。

函数体在 `src/common/utility/exception_impl.cpp` 第 55 行起，一共三步：

```cpp
void RecoverableError(Status status, const char *file_name, u32 line) {
    status.AppendMessage(fmt::format("@{}:{}", infinity::TrimPath(file_name), line));
    if (IS_LOGGER_INITIALIZED()) {
        LOG_ERROR(status.message());
    }
    throw RecoverableException(status);
}
```

把位置追加到消息末尾；写一条错误日志；抛出异常。它和课程里的 `fail` 函数是同一种写法。

调用处长这样（`src/main/query_context_impl.cpp` 第 218 行起）：

```cpp
auto status = logical_planner_->Build(...);
if (!status.ok()) {
    RecoverableError(status);
}
```

下层函数用返回值报告状态，这一层检查以后把它转成异常抛出去。接住它的地方就是前面 `entry_catch.cpp` 一节提到的查询入口。`UnrecoverableError` 的形状相同，接收的是一段文字，抛出的是 `UnrecoverableException`，用于「代码有缺陷才会走到」的情况。

两个工程的做法并排放在一起：

| 比较项 | Hector | Infinity |
| --- | --- | --- |
| 错误用什么描述 | `absl::Status`、`absl::StatusOr<T>` | 自己的 `Status` 类 |
| 错误怎样到达入口 | 每一层用宏检查并 `return`。 | 检查以后调用 `RecoverableError` 抛异常。 |
| 中间层要写什么 | 每次调用都包一个宏。 | 什么都不用写。 |
| 从函数声明能看出会失败吗 | 能，返回类型就是 `Status`。 | 不一定，要读函数体或者文档。 |

两种做法没有对错，各自付出了不同的代价。

## 这一篇讲了什么？

| 看到的写法 | 读作 |
| --- | --- |
| `throw 对象;` | 抛出异常，本函数到此为止。 |
| `try { } catch (const E& e) { }` | 接住类型为 E（或其派生类）的异常。 |
| `catch (...)` | 接住任何异常，放在最后兜底。 |
| `class X : public std::exception` 加 `what()` | 自定义异常类型。 |
| 返回类型是 `Status` 或 `StatusOr<T>` | 这个函数用返回值报告成败，调用方必须检查。 |
| `assert(条件)` | 条件不成立说明代码有缺陷，立刻终止。 |
| `#define 名字(参数) 内容` | 宏：编译前做文字替换。 |
| 行尾的 `\` | 宏定义延续到下一行。 |
| `#x`、`a##b` | 把参数变成文字；把两段文字粘成一个名字。 |
| `do { ... } while (false)` | 把多条语句包成一条。 |
| `XXX_RETURN_IF_ERROR(调用)` | 调用失败就让当前函数返回这个错误。 |
| `XXX_ASSIGN_OR_RETURN(变量, 调用)` | 调用失败就返回错误，成功就把值存进变量。 |

读不懂一个宏时，用 `clang++ -E -P 文件 | tail -n 行数` 看它展开以后的样子。

最后一篇请读[读真实工程、小结、练习和自测](5-summary.md)。
