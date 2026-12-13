# 第 11 章　谁来读懂请求，谁来执行，怎样验证答案？

把“取出编号小于 7 的行”写在纸上。一个程序可以把它当文字读进来，另一个程序可以直接收到已经填好的数字。要理解数据库，先把“如何传话”和“收到以后怎么做”分开。

先练一遍只需要标准库的查询，再选一条你想看的路线。下面每组都可以单独运行。在 CLion 里只看到第一组时，先看右上角当前的构建配置。终端里用新目录配置出来的程序不会自动加入 CLion 正在使用的构建目录。

| 今天想观察什么？ | 准备工作 | 从哪里开始？ |
| --- | --- | --- |
| 我改了查询里的数字，为什么少了一条结果？ | 在总工程里直接运行。 | 先读 [s11_filter_text](query/filter_text.cpp)。 |
| 接口文件怎样变成能调用的 C++ 函数？ | 在本章第二节的命令中启用 `LEARN_RPC`。 | 比较 [lookup.proto](rpc/lookup.proto) 和 [服务实现](rpc/service.cpp)。 |
| 测试为什么会失败？计时的数字表示什么？ | 在本章第三节的命令中启用 `LEARN_QUALITY`，并且先准备好三份第三方源码。 | 读 [unit.cpp](quality/unit.cpp) 和 [bench.cpp](quality/bench.cpp)。 |

后两组练习都要用到别人写的库。这些库怎样进入工程，[第 7 章的包讲义](../07-build/cmake/packages.md)已经讲过三种方式，本章会把三种都用一遍。本章有几处「改一处再观察」的实验，做完请把文件恢复原样。

## 1. 先用标准库读一小段查询

假设一张表的第一列叫 c1，四行的值依次是 2、4、6、8。你想取出满足 `c1 < 7` 的行。以下三个练习各有自己的数据，在总工程里就能运行。

| 本次要回答的问题 | 运行哪个程序？ | 有什么可以改？ |
| --- | --- | --- |
| 条件中的列名和数字怎样分开？ | [s11_parse](query/parse.cpp) 从文本中先读出 c1，再读出小于号，最后读出整数 7。 | 把 7 换成 5，观察打印的数字。这个练习只识别约定好、用空格分隔的一种写法。 |
| 谁负责从一批数据中删除不符合条件的行？ | [s11_operator](query/operator.cpp) 让过滤对象执行一次操作，留下 2、4、6。 | 把删除条件改成大于等于 5，看看还剩几行。 |
| 能不能先看第一列，少读几次第二列？ | [s11_lazy](query/lazy.cpp) 打印 `10 20 30 reads=3`。 | 把上限换成 3，这时只需要读一次第二列。 |

这三个练习都用 7 作为原来的上限。试过后先把各自的上限改回 7，再运行测试。

数据库把具体做一件工作的对象叫算子。例如，过滤算子接收一批记录，留下满足条件的部分。逻辑计划写清楚想做的工作，物理计划则确定实际用什么办法完成它。比如，同样是找出小于 7 的行，可以逐行检查，也可以借助已经排好序的索引查找。

### 怎样把刚读到的数字交给过滤函数？

上面三个文件各演示一个动作。现在打开 [filter_text.cpp](query/filter_text.cpp)，运行 `s11_filter_text`。只有这个例子把读取上限和删除记录放进了同一段程序。

```cpp
text >> column >> symbol >> limit;
```

`std::istringstream` 让程序可以像读输入一样读一段已有的文字。这里的两个大于号表示从输入流中提取数据。左边每次都是输入流，右边变量的类型决定读到的内容按什么解释。第一次把文字 c1 交给字符串 column，第二次把一个字符交给 symbol，第三次把文本中的 7 变成整数放进 limit。

```cpp
auto removed = std::erase_if(labels, [limit](int value) { return value >= limit; });
```

第 5 章的匿名函数在这里记住了上限 7。`erase_if` 会删掉判断结果为真的项，并把删掉的项数交给 removed。这里用户的要求是「保留小于 7 的数」，所以回答“要删掉吗”时就要写大于等于 7。

| 当前读到的值 | 它大于等于 7 吗？ | 这一项怎么办？ |
| --- | --- | --- |
| 2 | 否。 | 保留 2。 |
| 4 | 否。 | 保留 4。 |
| 6 | 否。 | 保留 6。 |
| 8 | 是。 | 删除 8。 |

第一次运行时，控制台第一行是 `c1 < 7 removed=1`，随后依次打印 2、4、6。只把输入文字改成 `c1 < 5`，第一行变成 `c1 < 5 removed=2`，随后只有 2 和 4。做完请把 5 改回 7。

只把输入文字中的 `c1 < 7` 换成 `c1 > 7`，为什么程序还会留下 2、4、6？请沿着变量 `symbol` 找到它最后一次被使用的地方。这个例子只把符号打印出来，筛选规则始终是「小于」。观察完把输入文字改回 `c1 < 7`。真实的 Infinity 要识别整句数据库查询语言 SQL，还要检查表和列是否存在。四个小程序都没有实现完整的 SQL 语法。

### 去读真正的执行计划

打开 [Infinity 的查询上下文](../source-guide/Infinity.md#query)，在 `src/main/query_context_impl.cpp` 里找以下几处调用。读每一处时，先看输入由谁准备，执行后哪个变量接住了结果。

| 找哪句代码？ | 这时已经知道了什么？ |
| --- | --- |
| `logical_planner_->Build(base_statement, bind_context)` | 语句已经被识别。逻辑计划器根据它安排要做的工作。这里返回的是状态，随后调用 `LogicalPlans()` 才取得计划。 |
| `optimizer_->optimize(logical_plan, ...)` | 现在有了一份逻辑计划，可以尝试减少无用工作。例如本章的 `s11_lazy` 演示了为何能推迟读取部分列。 |
| `BuildPhysicalOperator(logical_plan)` | 计划要落实为实际执行的对象。回想 `s11_operator` 中 `step.execute(batch)` 怎样进入 Filter。 |
| `physical_plans.push_back(std::move(physical_plan))` | 当前这份计划由容器接手。下一段使用 `.get()` 取得地址交给片段构建器，容器仍持有这些计划。 |
| `scheduler_->Schedule(...)` 和 `plan_fragment->GetResult()` | 调度器安排任务，查询上下文再取回结果。拿到结果之后，代码还会执行事务提交。 |

## 2. 客户端和服务端怎么约定一条请求的样子？

这次有两个独立的实验。`message.cpp` 把三个坐标写成字节，再读回来。`call.cpp` 让客户端发送两个坐标，请服务端数一数。两次的输入不同，所以一个会打印 `count=3`，另一个会打印 `dimensions=2`。先看 [lookup.proto](rpc/lookup.proto)。客户端和服务端按这份文件约定消息中有哪些字段，各个字段能装什么值。Protocol Buffers，简称 Protobuf，负责按这些约定在对象与字节之间转换。gRPC 是远程过程调用框架，让程序可以通过调用方法向服务发请求。

### 第一步，先弄清楚谁规定字段，谁填入数值

打开 [lookup.proto](rpc/lookup.proto)。最上面的 `syntax = "proto3";` 选择协议语法，`package lesson;` 给这些名字分组。生成 C++ 代码后，客户端可以用 `lesson::Request` 指明要用哪个请求类型。

| 协议里怎么写？ | C++ 代码里怎么用？ | 程序实际做了什么？ |
| --- | --- | --- |
| `uint32 id = 1;` | `request.set_id(7);` | 字段编号是 1，它保存的是一个 32 位无符号整数。这次传进去的值是 7。 |
| `repeated float coordinates = 2;` | `request.add_coordinates(3);` | 字段编号是 2。每次调用都会追加一个浮点数。编号 2 没有限制能放几个坐标。 |
| `uint32 dimensions = 1;` | `reply->set_dimensions(request->coordinates_size());` | 回复和请求分别编号。服务先数收到的坐标，结果是 2，再把它放进回复的第 1 个字段。 |
| `rpc Count(Request) returns (Reply);` | `client->Count(&context, request, &reply);` | 接口约定一次请求对应一次回复。C++ 调用还要传入上下文，并且会得到本次调用的状态。 |

协议里的字段号让读消息的人能分辨收到的是哪一个字段。每次换一批坐标都可以构造新请求，不需要改动字段号。要复习重复字段会生成哪些方法，可以读 [Protobuf 的 C++ 代码生成说明](https://protobuf.dev/reference/cpp/cpp-generated/)。

### 第二步，让本机找到三个现成的包

这一节用的三个库是 Abseil、Protobuf 和 gRPC。它们体积很大，从源码编译要很久，所以采用第一种引入方式：先用 Homebrew 把编译好的库装到本机，再让 CMake 用 `find_package` 去找。动手之前先确认本机有没有这三个包。

```bash
brew list --versions abseil protobuf grpc
```

本机的输出如下。三个名字回来三行，说明都已经安装。

```text
abseil 20260817.0
grpc 1.85.2
protobuf 36.2
```

如果少了某一行，说明那个包没有安装，可以执行 `brew install abseil protobuf grpc`。安装会联网下载，而且 gRPC 还会带来不少它自己依赖的包，请自己决定要不要装。不想安装时可以先做第 12 章，这一节的代码仍然可以打开阅读。

以下命令在学习工程根目录执行。它们使用一个独立的构建目录，不影响 CLion 的默认配置。

```bash
cmake -S . -B build/rpc -G Ninja -DCMAKE_PREFIX_PATH=/opt/homebrew -DLEARN_RPC=ON
cmake --build build/rpc --target s11_status s11_message s11_rpc
ctest --test-dir build/rpc -R '^s11_(status|message|rpc)$' -V
```

第一行的 `LEARN_RPC` 决定是否读入 [rpc 目录的构建清单](rpc/CMakeLists.txt)，清单开头的三行 `find_package` 就是在找这三个包。`CMAKE_PREFIX_PATH` 告诉 CMake 额外到哪个安装位置去找。在这台苹果芯片的电脑上，CMake 默认就会搜索 `/opt/homebrew`，本机实测去掉这个参数也能配置成功。保留它是为了让你认识这个参数：库装在别的位置时，就要靠它指路。第二行会先调用协议编译器 protoc 生成代码，再编译练习。最后的 `-V` 让 CTest 打印各个程序的输出。

配置成功以后，可以查看 CMake 到底在哪里找到了这三个包。

```bash
grep -E '^(absl|Protobuf|gRPC)_DIR' build/rpc/CMakeCache.txt
```

```text
Protobuf_DIR:PATH=/opt/homebrew/lib/cmake/protobuf
absl_DIR:PATH=/opt/homebrew/lib/cmake/absl
gRPC_DIR:PATH=/opt/homebrew/lib/cmake/grpc
```

每个目录里都放着这个库随安装带来的**包配置文件**，例如 `absl_DIR` 指向的目录里有 `abslConfig.cmake`。`find_package` 找的就是这种文件，它读完以后工程里才有 `absl::statusor` 这样可以链接的目标。如果配置失败并且报告 `Could not find a package configuration file provided by "gRPC"`，说明 CMake 在所有搜索位置都没有找到这种文件。排查的四个步骤写在[包讲义的「找不到包时怎样排查」](../07-build/cmake/packages.md)一节。

> 📝 **工程经验**：依赖没装好时，CMake 默认的报错很长，新人往往看不出下一步该做什么。所以有的工程会自己检查结果，给出一句能直接照做的提示。Hector 的 `cmake/HectorDeps.cmake` 第 7 到 20 行就是这样：三个 `find_package` 都不写 `REQUIRED`，找不到时用 `message(FATAL_ERROR "gRPC not found: run 'brew install grpc'")` 这样的句子中止配置。第 22 到 24 行还把找到的版本和目录打印出来，方便核对用的是不是预期的那一份。

| 打开哪个文件？ | 应当看到什么？ |
| --- | --- |
| [status.cpp](rpc/status.cpp) | Abseil 是一组 C++ 常用工具。它的 `StatusOr<int>` 要么装着编号，要么给出失败原因。查 cat 时得到 7，查 dog 时得到 `NOT_FOUND`。 |
| [message.cpp](rpc/message.cpp) | 一个请求被编码成字节，再读进另一个对象。输出 `decoded=1 id=7 count=3` 表示解码成功，编号和三个坐标都传了过去。 |
| [call.cpp](rpc/call.cpp) | 这一次客户端只添加两个坐标。程序调用真正的 gRPC 接口，打印 `dimensions=2`。客户端和服务同处一个进程，不需要监听端口。 |

### 第三步，按文件名找到框架自动生成的代码

终端里运行下面的命令。这里用 `ls` 列出文件，再用 `grep -n` 显示包含 Count 的代码和行号。最后一行命令只取前几条结果。

```bash
ls build/rpc/11-frameworks/rpc/lookup*.{h,cc}
grep -n 'Status Count(' build/rpc/11-frameworks/rpc/lookup.grpc.pb.h | head -3
```

| 文件 | 先搜索什么？ | 为什么从这里开始？ |
| --- | --- | --- |
| `lookup.pb.h` | 搜索 `coordinates_size()`。 | 你能看到请求对象怎样声明读取坐标数量的方法。 |
| `lookup.pb.cc` | 搜索 `Request`。 | 这里有请求消息的实现代码。部分短函数也会直接定义在头文件中。 |
| `lookup.grpc.pb.h` | 搜索 `class Stub` 和 `class Service`。 | 前者提供客户端调用方法，后者给服务端提供可以重写的方法。 |
| `lookup.grpc.pb.cc` | 搜索 `/lesson.Vectors/Count` 和 `service->Count`。 | 可以找到这次调用的方法名，以及服务端把它交给具体实现的地方。 |

回到 [rpc/CMakeLists.txt](rpc/CMakeLists.txt)。`s11_proto` 是保存这些生成代码的库。第一次 `protobuf_generate` 生成消息，第二次借助 gRPC 插件生成调用和服务接口。代码写 `#include "lookup.pb.h"` 时，编译器能找到构建目录里的文件，因为 `s11_proto` 公开了那一层目录，`s11_message` 又链接了它。修改接口时请回到 `.proto`，下次构建可能重写自动生成的文件。

### 第四步，区分查询失败、消息内容和通信状态

在 [status.cpp](rpc/status.cpp) 里，`absl::StatusOr<int>` 说明 lookup 要交回一个整数或一个错误。查询 cat 时，`result.ok()` 为真，`*result` 取到编号 7。查询 dog 时，`result.status().code()` 从错误状态里取出错误类别 `NOT_FOUND`。代码还设置了消息 `no such row`，它和错误类别是两个不同的值。想看消息，可以临时把 `code()` 改成 `message()`，构建并运行 `s11_status`，看到 `7 no such row` 后恢复原样。这个程序没有发送消息。[Abseil 状态说明](https://abseil.io/docs/cpp/guides/status)介绍了这两种取值方式。

接下来只运行 [message.cpp](rpc/message.cpp)。它先写入编号 7 和三个坐标，再把请求变成一段字节。这叫序列化。变量 bytes 的类型是 `std::string`，这里用它保存二进制数据，直接打印未必能读懂。另一个对象 copy 调用 `ParseFromString(bytes)` 把这些数据读回来。这个过程叫反序列化。解码成功时得到 `decoded=1`，后面的 `id=7 count=3` 是从 copy 读出来的。

最后运行 [call.cpp](rpc/call.cpp)。它会新建另一个请求，其中只有 3 和 4 两个坐标。因此输出 `dimensions=2`，和上一个独立程序的 `count=3` 并不矛盾。

### 第五步，亲手跟一次调用

先读[服务声明](rpc/service.h)。`Counter` 继承了生成的服务类。编译器根据 `override` 检查 Count 是否真的重写了基类中的方法。实现里第一个参数只有类型 `grpc::ServerContext*`，因为这个方法无需读取服务端上下文，就没有给这个形参取名字。

再打开 [call.cpp](rpc/call.cpp)，沿着变量的创建顺序看。

| 运行到哪一行？ | 这一步得到了什么？ |
| --- | --- |
| `Counter service;` | 服务对象知道如何统计坐标。 |
| `builder.RegisterService(&service);` | 程序把这个对象的地址交给构建器，告诉它收到请求后由谁处理。 |
| `auto server = builder.BuildAndStart();` | 构建器启动服务，局部变量 server 持有运行中的服务。 |
| `server->InProcessChannel(...)` | 客户端通过一条进程内通道访问服务。这次实验没有跨机器发送消息。 |
| `lesson::Vectors::NewStub(channel)` | 客户端得到一个代理对象，以后对它调用 Count。 |
| `auto status = client->Count(&context, request, &reply);` | 这是同步调用。得到调用结果后，程序才会执行下一行。 |
| `server->Shutdown();` | 本次实验做完，程序关闭服务。 |

为什么调用中间的 request 没有取地址，而前后的两个变量都用了 `&`？在生成的 `lookup.grpc.pb.h` 中，把客户端和服务端两个声明的形参放在一起看。下表省略命名空间，保留了指针和引用。

| 形参 | 客户端代理接收什么？ | 服务端方法接收什么？ |
| --- | --- | --- |
| 上下文 | `ClientContext*` 接收调用方的上下文地址。 | `ServerContext*` 接收服务这一侧的上下文地址。 |
| 输入 | `const Request&` 只读借用请求，传对象本身就可以。 | `const Request*` 通过指针读请求，因此[实现](rpc/service.cpp)里写 `request->coordinates_size()`。 |
| 输出 | `Reply*` 让框架把收到的内容写进客户端的 reply。 | `Reply*` 让服务把要发回的内容写进回复。 |

这些参数是通信双方各自使用的 C++ 接口。跨进程通信时，客户端的内存地址对另一端没有同样的意义。需要传递的是请求和回复里的数据。[gRPC 的 C++ 教程](https://grpc.io/docs/languages/cpp/basics/)也把客户端调用代码和服务实现分开讲。

请看返回语句 `return status.ok() && reply.dimensions() == 2 ? 0 : 1;`。这里要同时检查两件事。通信成功了吗？回复里的结果是预期的 2 吗？只有两个条件都成立，程序才交回退出代码 0。现在临时注释掉 `request.add_coordinates(4);`，再运行下面两条命令。

```bash
cmake --build build/rpc --target s11_rpc
ctest --test-dir build/rpc -R '^s11_rpc$' --output-on-failure
```

本机实验中，程序打印了 `dimensions=1`，退出代码是 1，CTest 判定测试失败。服务收到一个坐标，回复的数也确实是 1。测试仍期待两个坐标，这次失败告诉我们输入已经改变。把注释去掉，重新执行这两条命令，测试就会通过。

在 Hector 里看 `proto/CMakeLists.txt`，你会见到更直接的 `add_custom_command`。其中 OUTPUT 列出要生成的文件，COMMAND 写具体命令，DEPENDS 列出哪些输入变更后需要重新生成。可以对照[生成代码的构建规则](../07-build/cmake/projects.md)逐项核对。再读 `src/server/proto_convert.cpp`，观察服务层如何把协议消息翻译成库内部使用的对象。Infinity 在另一条入口上采用 Thrift 来约定接口，还提供网页请求和兼容 PostgreSQL 协议的入口。具体位置见 [Infinity 源码清单](../source-guide/Infinity.md#write)。

最后去看 Hector 的 `src/server/hector_service.cpp` 中的 `HectorServiceImpl::Search`。先找 `engine_.GetTable`，它根据请求定位表。接着 `SearchRequestFromProto` 生成内部使用的查询参数，`table->Search` 取回命中记录。这三次调用都用到了 `HECTOR_ASSIGN_OR_RETURN`。其中任何一步失败，匿名函数都会提前交回错误状态。三次都成功时，`SearchResultToProto` 才会将结果填进回复。结合[第 6 章的立即调用](../06-generic/templates/immediate.cpp)，找出外层方法为什么还能执行 `Finish("Search", status)`。

## 3. 怎样知道改动是对的，又真的更快？

先在默认工程运行 [s11_clock](timing/clock.cpp)。输出中的 14 来自 1、2、3 的平方和。ns 表示纳秒，十亿纳秒是一秒。这个小计算可能被编译器提前算完，而且读时钟本身也需要时间。因此一次读数不能说明两个算法谁更快。

接下来的三个练习要用三个第三方库：写测试用的 GoogleTest，测量耗时用的 Google Benchmark，打印日志用的 spdlog。它们由开关 `LEARN_QUALITY` 控制，默认关闭，因为打开以后配置阶段要取得三份源码。

### 三份源码从哪里来

[构建清单](quality/CMakeLists.txt)用第二种引入方式 `FetchContent` 取得它们。清单里登记了每个库的仓库地址和固定版本，配置时 CMake 把源码放进构建目录的 `_deps` 子目录，再和我们的代码一起编译。你有两种办法让配置成功，按自己的情况选一种。

**办法一：让 CMake 联网下载。**这是不加任何额外参数时的默认行为。

```bash
cmake -S . -B build/quality -G Ninja -DCMAKE_BUILD_TYPE=Release -DLEARN_QUALITY=ON
```

配置时 CMake 会访问 GitHub，把三个仓库各下载一个版本，所以需要网络，第一次配置也会比平时慢。编写这份讲义的环境不能联网，这条命令的下载过程**没有实际验证过**，清单里的仓库地址和版本号与 Hector 的 `cmake/HectorDeps.cmake` 第 28 到 52 行一致。

**办法二：指向本机已有的源码，完全不联网。**如果你的电脑上已经有这三份源码，就把它们集中放到一个自己的目录里，例如 `~/cpp-deps`，让里面有 `googletest-src`、`benchmark-src`、`spdlog-src` 三个子目录。构建过 Hector 的电脑上，这三个目录可以从 Hector 构建目录的 `_deps` 里复制出来。

```bash
mkdir -p ~/cpp-deps
cp -R ../Hector/build/release/_deps/{googletest,benchmark,spdlog}-src ~/cpp-deps/
ls ~/cpp-deps
```

请复制一份再用，不要让课程直接指向别的工程的构建目录。那个目录归 Hector 的构建管理，清理以后就没有了；而且 Benchmark 的清单在配置时会对自己的源码目录执行 git 命令，直接指过去等于让一个工程去碰另一个工程的构建产物。

然后用下面的命令配置、构建、测试。

```bash
cmake -S . -B build/quality -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DLEARN_QUALITY=ON \
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$HOME/cpp-deps/googletest-src" \
  -DFETCHCONTENT_SOURCE_DIR_BENCHMARK="$HOME/cpp-deps/benchmark-src" \
  -DFETCHCONTENT_SOURCE_DIR_SPDLOG="$HOME/cpp-deps/spdlog-src"
cmake --build build/quality --target s11_unit s11_bench s11_log
ctest --test-dir build/quality -R '^s11_(unit|bench|log)$' -V
```

`FETCHCONTENT_SOURCE_DIR_` 加上大写的登记名，是 `FetchContent` 自己认识的变量。它有值时，CMake 直接读这个目录，不再下载，清单一个字都不用改。三行太长时可以换成课程提供的简写 `-DLESSON_DEPS="$HOME/cpp-deps"`，[清单](quality/CMakeLists.txt)开头的那个循环会替你把它展开成上面三个变量，并且自动打开 `LEARN_QUALITY`。

这一步用系统自带的编译器就可以，不需要换成 Homebrew 的 LLVM。选 Release 是因为后面要读性能数字，没有优化的程序测出来的时间没有参考价值。

> 📝 **工程经验**：阅读一个陌生工程时，先在清单里搜索 `FetchContent`，弄清楚配置阶段会不会联网，再决定在哪里运行第一次配置。在不能联网的环境里，例如公司内网的自动构建机器，通常的做法是提前把依赖的源码准备在固定位置，再用 `FETCHCONTENT_SOURCE_DIR_<名字>` 指过去。想确认配置真的没有偷偷下载，可以再加上 `-DFETCHCONTENT_FULLY_DISCONNECTED=ON`，这时缺少任何一份源码，配置都会立刻报错而不是去下载。

### 同一个库，换另外两种方式引入

GoogleTest 在清单里留了一个选择变量 `S11_GTEST_FROM`，让你用同一份练习把三种引入方式都走一遍。无论选哪一种，`s11_unit` 链接的目标名都是 `GTest::gtest_main`，测试代码一个字都不用改。

| `S11_GTEST_FROM` 的值 | 清单里走哪条命令 | 需要你事先准备什么 |
| --- | --- | --- |
| `FETCH`，这是默认值 | `FetchContent_Declare` 加 `FetchContent_MakeAvailable` | 网络，或者上面的本地源码目录。 |
| `SUBDIR` | `add_subdirectory` | 一份本地源码，并用 `S11_GTEST_DIR` 指出它的位置。 |
| `PACKAGE` | `find_package(GTest CONFIG REQUIRED)` | 一份已经编译并安装好的 GoogleTest，例如 `brew install googletest`。 |

先试 `SUBDIR`。在配置命令里把 GoogleTest 那一行换成下面两个参数，其余不变，再换一个新的构建目录，例如 `build/quality-subdir`。

```bash
  -DS11_GTEST_FROM=SUBDIR -DS11_GTEST_DIR="$HOME/cpp-deps/googletest-src" \
```

再试 `PACKAGE`。本机没有安装 GoogleTest，直接把参数换成 `-DS11_GTEST_FROM=PACKAGE` 配置，会得到下面的报错。

```text
CMake Error at 11-frameworks/quality/CMakeLists.txt:21 (find_package):
  Could not find a package configuration file provided by "GTest" with any of
  the following names:

    GTest.cps
    gtest.cps
    GTestConfig.cmake
    gtest-config.cmake
```

它说的是：CMake 找遍了所有位置，没有找到 GoogleTest 的包配置文件，后面列出的四个名字就是它认的文件名。执行 `brew install googletest` 以后，这个文件会出现在 `/opt/homebrew/lib/cmake/GTest` 里，配置就能通过。编写讲义时没有在本机执行这次安装，验证用的是另一条等价的路：把 GoogleTest 源码编译后安装到一个临时目录，再用 `-DCMAKE_PREFIX_PATH` 指向那个目录，配置和测试都通过了。Homebrew 安装后的那个路径是按它的目录规则推出来的，没有实际核对。

三种方式各适合什么情况，[包讲义](../07-build/cmake/packages.md)有完整的比较，这里只记结论：体积大、编译慢的库用装好的包，例如上一节的 gRPC；体积小、需要和工程用同一套编译选项的库用 `FetchContent`，例如这一节的三个库；想把依赖的源码和自己的代码放在一起管理时用 `add_subdirectory`。

Hector 用的就是前两种的组合。Infinity 用的是第四种工具 vcpkg：它是一个专门管理 C++ 第三方库的程序，工程在 `vcpkg.json` 里列出需要的库，vcpkg 负责下载、编译并让 `find_package` 找到它们。Infinity 保存元数据用的键值存储库 RocksDB 就是这样引入的。参照[两种构建方式](../source-guide/Infinity.md#build)检查包名和链接目标名，vcpkg 的工作方式见[工具链文件和 vcpkg](../07-build/cmake/toolchain.md)。

### CTest 告诉我通过了一项，为什么 GoogleTest 说通过了两项？

打开 [unit.cpp](quality/unit.cpp)。第一段 `TEST(Distance, SamePoint)` 用两个相同的坐标 7 检查距离平方是否为零。第二段 `TEST(Distance, ReverseOrder)` 把 7 和 2 传给[第 7 章的库函数](../07-build/02-library/src/distance.cpp)。先用 7 减去 2，再用差值 5 乘以自己，得到 25。

`TEST` 是框架提供的宏。第一个名字把相关测试放在一组，第二个名字说明这一项在测什么。测试组名和用例名合在一起就得到 `Distance.ReverseOrder`。用例中的 `EXPECT_EQ(25, lesson::squared_distance(7, 2))` 要求两项相等。左边写你事先算出的答案，右边写实际调用。两者不同，GoogleTest 就会把这项标为失败，并报告差异。

再从 [quality/CMakeLists.txt](quality/CMakeLists.txt) 中找到 `s11_unit`。它把 `unit.cpp`、第 7 章的库和 `GTest::gtest_main` 放在一起。最后这个目标提供了程序入口，负责初始化 GoogleTest 并运行登记的测试。这里用 `add_test` 向 CTest 登记了一次程序调用，所以 CTest 数到一项，程序里面的 GoogleTest 能数到两个用例。

```bash
ctest --test-dir build/quality -R '^s11_unit$' -V
./build/quality/11-frameworks/quality/s11_unit --gtest_filter=Distance.ReverseOrder
```

第一条命令按 CTest 名字挑程序，两个用例都会执行。第二条命令直接运行已经编译的程序，再让 GoogleTest 只挑其中的 `Distance.ReverseOrder`。你应该先看到两项通过，再看到一项通过。

### 主动制造一次错误，再从报告定位到代码

只把第二个 `EXPECT_EQ` 左边的 25 改成 24。重新编译，再运行检查。如果直接执行 CTest，它会运行原来的可执行文件，你刚改的源代码还没有生效。

```bash
cmake --build build/quality --target s11_unit
ctest --test-dir build/quality -R '^s11_unit$' --output-on-failure
```

本机报告中有这样几行。

```text
Expected equality of these values:
  24
  lesson::squared_distance(7, 2)
    Which is: 25
```

先看失败用例名，再看 `unit.cpp` 后面的行号。报告中的 24 是刚才写进去的预期值，25 是函数实际算出的数。这次手算也得到 25，所以应把用例改回 25，保留原来的库函数。重新执行上述两条命令，测试会恢复通过。想进一步了解断言如何记录失败，可以读 [GoogleTest 入门说明](https://google.github.io/googletest/primer.html)。

### 单独读懂一行性能测试结果

打开 [bench.cpp](quality/bench.cpp)。它和上面的测试共用第 7 章的库函数。`BENCHMARK(MeasureDistance)` 登记的是要重复测量的函数，`benchmark::benchmark_main` 提供程序入口。参数 `benchmark::State& state` 由框架传入。`for (auto _ : state)` 每轮执行一次计算，下划线在这里是一个普通变量名，循环体不需要读取它。`DoNotOptimize(result)` 用来避免编译器因为后面没人读取结果就把计算省掉。

```bash
./build/quality/11-frameworks/quality/s11_bench --benchmark_min_time=0.01s
```

本机一次短测试输出如下。每次运行的数值可能不同。

```text
Benchmark                Time             CPU   Iterations
MeasureDistance      0.819 ns        0.818 ns     17252002
```

这一轮重复了 17,252,002 次。Time 是每次迭代平均经过的时间，CPU 是每次迭代平均消耗的处理器时间。这里的一轮只算一对整数的距离平方。它没有读文件、扫描向量表或等待网络，不能用这个数字估计一次数据库请求需要多久。

本机还提示无法从系统读取处理器频率，并且未能把线程固定到某个处理器核心。计时结果仍有输出，频率估计不可靠。做性能对比时，先保持输入规模、构建方式和机器负载尽可能一致，再比较多轮读数。

### 日志里的两个数字从哪里来？

打开 [log.cpp](quality/log.cpp)。`s11_log` 用 spdlog 打印了一条信息级别的运行日志。格式串 `"row={} distance={}"` 里的两个占位符按顺序使用后面的 7 和 25，所以你会在时间与 `[info]` 后面看到 `row=7 distance=25`。这里两个数字都由示例直接给出。换成真实的查询，就需要把计算出的行号和距离传进去。第 9 章的预写日志还要给故障恢复程序读取，两者用途不同。

## 4. 读到陌生框架时，从哪个文件开始？

先找能运行的最小测试，记住输入和期望值。接着在构建清单中找它链接的目标，再追到代码中的第一次调用。你可以拿两份文件自测。读 [unit.cpp](quality/unit.cpp) 时，解释 main 藏在哪里。读 [service.cpp](rpc/service.cpp) 时，解释谁调用 Count，谁设置回复，谁检查回复是否正确。

## 读真实工程：两个数据库怎样引入这些框架

这一节第一遍可以跳过，等读源码导读之前再回来。

**Hector 把所有依赖集中在一个文件里。**打开 `cmake/HectorDeps.cmake`。第 7 到 20 行用 `find_package` 找 Abseil、Protobuf 和 gRPC，和本章第 2 节是同一种方式。第 28 到 52 行用三个 `FetchContent_Declare` 登记 GoogleTest v1.17.0、Google Benchmark v1.9.4 和 spdlog v1.15.3，第 54 行的 `FetchContent_MakeAvailable` 才真正取得源码，和本章第 3 节是同一种方式，版本号也相同。第 35 到 39 行在读入 Benchmark 之前关掉它自带的测试和安装规则，本章的[清单](quality/CMakeLists.txt)里有同样的四行。

**Hector 的三个框架分别用在哪里。**`tests/CMakeLists.txt` 第 4 到 6 行让测试程序链接 `GTest::gtest_main`，第 21 行用 `gtest_discover_tests` 把程序里的每个用例单独登记给 CTest。本章的 `s11_unit` 用的是 `add_test`，所以 CTest 只数到一项；换成 `gtest_discover_tests` 以后，CTest 就能数到每一个用例，[从零搭工程](../07-build/05-from-scratch/README.md)的第四步用的就是这种写法。`bench/CMakeLists.txt` 第 2 行让基准程序链接 `benchmark::benchmark_main`。`proto/CMakeLists.txt` 第 13 到 24 行用 `add_custom_command` 调用协议编译器，第 26 行把生成的四个文件做成 `hector_proto` 库，对应本章 [rpc 清单](rpc/CMakeLists.txt)里的 `s11_proto`。

**Infinity 用 vcpkg 引入几十个库。**它的 `vcpkg.json` 列出了需要的库，其中第 31 行是 `rocksdb`。根清单 `CMakeLists.txt` 从第 93 行起是一长串 `find_package`，第 105 行就是 `find_package(GTest CONFIG REQUIRED)`，和本章 `S11_GTEST_FROM=PACKAGE` 走的是同一条命令，区别只在于那些包配置文件是 vcpkg 准备的，不是 Homebrew 准备的。`src/CMakeLists.txt` 第 362 行在链接列表里写了 `RocksDB::rocksdb`。

> 📝 **工程经验**：不管库是怎样取得的，清单里最后链接的都是带两个冒号的目标名，例如 `GTest::gtest_main`、`RocksDB::rocksdb`。这种名字只可能是目标，拼错了 CMake 在配置时就会报错；不带冒号的名字拼错了，CMake 会把它当成一个库文件名交给链接器，要等到链接才失败，报错也更难懂。读陌生清单时，顺着这些带冒号的名字去找对应的 `find_package` 或 `FetchContent_Declare`，就能知道每个依赖的来历。

## 本章小结

1. **必须掌握**：一条查询先被解析成结构，再由算子执行。逻辑计划说明要做什么，物理计划决定怎样做。
2. **必须掌握**：`.proto` 文件是客户端和服务端的约定，构建时由协议编译器生成 C++ 代码。要改接口就改 `.proto`，不要改生成的文件。
3. **必须掌握**：一次调用要分开检查三件事：通信是否成功，回复里的数据是否符合预期，业务上的查找是否成功。
4. **必须掌握**：第三方库有三种常见的引入方式。装好以后用 `find_package`；用 `FetchContent` 在配置时取得源码；用 `add_subdirectory` 读入本地源码。无论哪一种，最后都是链接一个目标名。
5. **必须掌握**：动手之前先用 `brew list --versions 包名` 确认库有没有装。`find_package` 失败时，先看它要找的包配置文件在不在。
6. **理解即可**：`FetchContent` 默认会联网，`FETCHCONTENT_SOURCE_DIR_<名字>` 可以让它改读本机目录。
7. **理解即可**：CTest 登记的一项测试是一次程序调用，程序内部可以有很多个 GoogleTest 用例。修改源码以后要先构建再运行测试。
8. **理解即可**：性能数字要在 Release 构建下读，并且要多轮比较。一次很小的计算的耗时不能用来估计一次完整请求的耗时。
9. **第一遍可以跳过**：vcpkg 的工作方式，以及 Hector 和 Infinity 引入各个库的具体行号。

## 动手练习

1. **给测试加一个用例。**在 [unit.cpp](quality/unit.cpp) 里增加第三个用例 `TEST(Distance, Negative)`，检查 `squared_distance(-3, 1)` 的结果。先手算预期值，再构建并运行 `s11_unit`。然后只用 `--gtest_filter` 运行你新写的这一个用例。
2. **换一种方式引入 GoogleTest。**用一个新的构建目录，把 `S11_GTEST_FROM` 设成 `SUBDIR` 重新配置并运行测试。配置成功以后，在构建目录里找一找 GoogleTest 的编译结果放在哪个子目录，和 `FETCH` 方式有什么不同。
3. **给协议加一个字段。**在 [lookup.proto](rpc/lookup.proto) 的 `Reply` 里增加一个字段 `float first = 2;`，让[服务实现](rpc/service.cpp)把收到的第一个坐标填进去，再让 [call.cpp](rpc/call.cpp) 把它打印出来。构建以后到构建目录里搜索 `set_first`，确认生成代码跟着变了。做完请恢复原样，因为测试检查的是原来的输出。
4. **制造一次找不到包。**把 [rpc/CMakeLists.txt](rpc/CMakeLists.txt) 第一行的 `absl` 临时改成 `abslx`，用一个新的构建目录配置，读懂报错的每一行，再按[包讲义](../07-build/cmake/packages.md)的步骤用 `--debug-find-pkg=abslx` 看 CMake 搜索了哪些位置。做完改回去。

## 自测题

1. `s11_unit` 里有两个 `TEST`，为什么 `ctest` 的汇总只显示一项测试？

<details>
<summary>答案</summary>

CTest 数的是 `add_test` 登记的次数。清单里只写了一次 `add_test(NAME s11_unit COMMAND s11_unit)`，它代表「运行一次这个程序」。程序内部有几个用例是 GoogleTest 自己统计的，CTest 只看程序的退出码。想让 CTest 逐个统计用例，要改用 `gtest_discover_tests`。
</details>

2. 你把 `unit.cpp` 里的预期值改错了，直接运行 `ctest`，测试却仍然通过。为什么？

<details>
<summary>答案</summary>

CTest 只负责运行已经编译好的程序，不负责编译。改了源码以后没有执行 `cmake --build`，运行的还是上一次编出来的旧程序。
</details>

3. 同事的电脑不能联网，他用带 `-DLEARN_QUALITY=ON` 的命令配置时卡住然后失败。你会让他怎么做？

<details>
<summary>答案</summary>

清单用 `FetchContent` 取得三个库，默认要联网下载。让他先从别处拿到三份源码放进一个本地目录，再在配置命令里用 `FETCHCONTENT_SOURCE_DIR_GOOGLETEST`、`FETCHCONTENT_SOURCE_DIR_BENCHMARK`、`FETCHCONTENT_SOURCE_DIR_SPDLOG` 分别指向它们，或者用课程提供的简写 `-DLESSON_DEPS=那个目录`。
</details>

4. gRPC 用 `find_package`，spdlog 用 `FetchContent`。为什么不都用同一种方式？

<details>
<summary>答案</summary>

两种方式的代价不同。gRPC 体积大，从源码编译要很久，装一份编译好的最省时间。spdlog 很小，跟着工程一起编译几乎不花时间，还能保证每个人用的是清单里固定的那个版本，并且和工程使用同一套编译选项。
</details>

5. 客户端调用 `client->Count(&context, request, &reply)` 以后，只检查 `status.ok()` 够不够？

<details>
<summary>答案</summary>

不够。`status.ok()` 只说明这次通信成功了，不说明回复里的内容正确。本章的实验里，少加一个坐标以后通信照样成功，回复的却是 1 而不是预期的 2。所以 `call.cpp` 的返回语句同时检查了状态和 `reply.dimensions()`。
</details>

学完以后，请打开[第 12 章的四行数据](../12-mini-engine/README.md)。把查询条件从 7 改成 5 前，先用本章的 `s11_filter_text` 预测哪些行还能参加距离比较。
