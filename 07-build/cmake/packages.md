# 六、用别人的库，先分清手里有什么

假设你要给程序加一个测试框架。你面对的可能是三种不同的情况：这个库已经装在电脑上；你只知道它的仓库地址；它的源码已经放在你的硬盘上。三种情况对应三种不同的写法。这一篇先教你判断自己属于哪一种，再讲每一种怎么写，最后讲找不到库时怎样排查。

配套的可运行例子有两处：[从零搭工程](../05-from-scratch/README.md)的第四步，以及[第 11 章](../../11-frameworks/README.md)的第二、三节。

## 第一步永远是：确认电脑上有没有

本机用 Homebrew 管理软件。它是 macOS 上常用的软件包管理工具，命令叫 `brew`。下面三条命令回答「有没有、在哪里、叫什么」。

```bash
brew list --versions abseil protobuf grpc googletest
brew info googletest
ls "$(brew --prefix)/lib/cmake/"
```

**第一条命令**列出已经安装的包和版本号，没有安装的包不会出现在输出里。本机的输出如下，四个名字只回来三行，说明 `googletest` 没有安装。

```text
abseil 20260817.0
grpc 1.85.2
protobuf 36.2
```

**第二条命令**显示一个包的介绍。本机的输出里有一行 `Not installed`，同时能看到 Homebrew 提供的版本。想安装时执行 `brew install googletest`，安装会联网下载，请自己决定要不要装。

**第三条命令**里的 `brew --prefix` 打印 Homebrew 的安装位置，本机是 `/opt/homebrew`。它下面的 `lib/cmake` 目录里，每个子目录对应一个可以被 CMake 找到的包。本机能看到 `absl`、`grpc`、`protobuf` 等目录。

再往里看一层。

```bash
ls /opt/homebrew/lib/cmake/protobuf
```

输出里有一个文件叫 `protobuf-config.cmake`。这种文件叫**包配置文件**，它是库的作者写好、随库一起安装的一份 CMake 脚本，里面描述了这个库有哪些目标、头文件在哪里、还依赖哪些别的库。后面要讲的 `find_package`，主要工作就是找到并执行这个文件。

## find_package：请 CMake 去找一个已经装好的包

[第 8 章的清单](../../08-concurrency/CMakeLists.txt)开头几行是最简单的例子。

```cmake
find_package(Threads REQUIRED)
add_executable(s08_join threads/join.cpp)
target_link_libraries(s08_join PRIVATE Threads::Threads)
```

第一行请 CMake 检查这个平台怎样支持线程。`REQUIRED` 表示找不到就在配置阶段停下并报错。第三行使用查找的结果。`Threads::Threads` 是一个导入目标，它不是本工程编出来的，而是 `find_package` 交给我们的一个名字，[目录、库和目标](targets.md)一篇解释过这个词。

CMake 找一个包有两种办法。

- 第一种办法是运行一份专门负责找这个库的脚本，这种脚本叫**查找脚本**，文件名是 `Find包名.cmake`。它通常由 CMake 自带，或者由使用者的工程提供。上面的 `Threads` 用的就是 CMake 自带的 `FindThreads.cmake`。
- 第二种办法是读库自己带来的**包配置文件**，文件名是 `包名Config.cmake` 或者 `包名-config.cmake`。上一节看到的 `protobuf-config.cmake` 就是。

现在的库大多自带包配置文件，所以第二种办法更常见。写法上可以用一个词指定用哪一种。

| 写法 | 含义 |
| --- | --- |
| `find_package(Threads REQUIRED)` | 不指定办法，先试查找脚本，再试包配置文件。 |
| `find_package(Threads MODULE REQUIRED)` | 只用查找脚本。 |
| `find_package(Protobuf CONFIG REQUIRED)` | 只用包配置文件。 |
| `find_package(absl CONFIG)` | 不写 `REQUIRED`，找不到也不报错。 |

最后一种写法需要调用者自己检查结果。CMake 会设置变量 `包名_FOUND`，例如 `absl_FOUND`。

完整的形式是 `find_package(包名 [版本] [CONFIG 或 MODULE] [REQUIRED] [COMPONENTS 组件...])`，方括号表示可以省略。`COMPONENTS` 用来只要一个大库的某几个部分，例如 Infinity 的 `find_package(Boost REQUIRED COMPONENTS asio)` 只要 Boost 里的 `asio`。

> 📝 **工程经验**：不写 `REQUIRED` 再自己检查 `_FOUND`，是为了给出比默认报错更有用的提示。Hector 的 `cmake/HectorDeps.cmake` 第 7 到 10 行先写 `find_package(absl CONFIG)`，发现 `absl_FOUND` 为假时用 `message(FATAL_ERROR "abseil not found: run 'brew install abseil'")` 直接告诉使用者该执行哪条命令。找到以后，第 22 到 24 行还把每个包的版本和所在目录打印出来，方便事后确认用的是哪一份。

## 找不到包时怎样排查

先在临时目录里制造一次失败，认识报错的样子。下面的清单故意把包名多拼了一个字母。

```bash
lab="$(mktemp -d)"
printf '%s\n' 'cmake_minimum_required(VERSION 3.28)' 'project(T LANGUAGES CXX)' \
  'find_package(Protobuff CONFIG REQUIRED)' > "$lab/CMakeLists.txt"
cmake -S "$lab" -B "$lab/out" -G Ninja
```

本机的报错如下。

```text
CMake Error at CMakeLists.txt:3 (find_package):
  Could not find a package configuration file provided by "Protobuff" with
  any of the following names:

    Protobuff.cps
    protobuff.cps
    ProtobuffConfig.cmake
    protobuff-config.cmake

  Add the installation prefix of "Protobuff" to CMAKE_PREFIX_PATH or set
  "Protobuff_DIR" to a directory containing one of the above files.
```

这段话其实已经把排查的方向都说了：CMake 在找这几个文件名，没有找到；你可以把库的安装位置加进 `CMAKE_PREFIX_PATH`，或者用 `包名_DIR` 直接指出包配置文件所在的目录。按下面的顺序检查。

**第一，包装了吗？** 执行 `brew list --versions 包名`。没有输出就是没装。

**第二，名字写对了吗？** 报错里列出了 CMake 期望的文件名。到 `ls "$(brew --prefix)/lib/cmake/"` 的结果里找有没有对得上的目录和文件。包名的大小写要和文件名对应，例如文件叫 `gRPCConfig.cmake`，清单里就要写 `find_package(gRPC ...)`。

**第三，CMake 去那个位置找了吗？** CMake 只在一组固定的位置下面找。下面的命令可以看到本机默认会找哪些位置。

```bash
cmake --system-information | grep '^CMAKE_SYSTEM_PREFIX_PATH'
```

本机的输出里有 `/opt/homebrew`。所以用 Homebrew 安装的包，不需要任何额外参数就能被找到。如果库装在别的位置，就要在配置时用 `-DCMAKE_PREFIX_PATH=那个位置` 告诉 CMake，多个位置之间用分号隔开。

**第四，让 CMake 把查找过程打印出来。** 把上面清单里的包名改成正确的 `Protobuf`，再加一个参数配置一次。

```bash
printf '%s\n' 'cmake_minimum_required(VERSION 3.28)' 'project(T LANGUAGES CXX)' \
  'find_package(Protobuf CONFIG REQUIRED)' > "$lab/CMakeLists.txt"
cmake -S "$lab" -B "$lab/out" -G Ninja --debug-find-pkg=Protobuf
```

输出很长。先找 `find_package considered the following locations` 这一句，它下面逐行列出了 CMake 尝试过的每一个路径。再看最后一段。

```text
  The file was found at

    /opt/homebrew/lib/cmake/protobuf/protobuf-config.cmake
```

**配置成功以后，怎样确认用的是哪一份？** 选中的目录记在缓存里。

```bash
grep '_DIR' "$lab/out/CMakeCache.txt"
```

能看到 `Protobuf_DIR:PATH=/opt/homebrew/lib/cmake/protobuf`。电脑上装了同一个库的两个版本时，这一行能告诉你 CMake 到底选了哪一个。

## 取得第三方库的三种方式

`find_package` 只解决「库已经装好」这一种情况。完整地看，取得一个第三方库有三种常见方式。

| 方式 | 你手里有什么 | 清单里写什么 |
| --- | --- | --- |
| 一、系统里已经装好 | 用 Homebrew 这类工具安装的库。 | `find_package(包名 CONFIG REQUIRED)` |
| 二、配置时取得源码 | 仓库地址和一个版本号。 | `FetchContent_Declare` 加 `FetchContent_MakeAvailable` |
| 三、源码已经在本地 | 一个放着库源码的目录。 | `add_subdirectory(那个目录 ...)` |

[第 11 章 quality 目录的清单](../../11-frameworks/quality/CMakeLists.txt)把三种方式写在了同一个 `if` 里，用变量 `S11_GTEST_FROM` 选择。三个分支取得的都是 GoogleTest。

```cmake
if(S11_GTEST_FROM STREQUAL "PACKAGE")
    find_package(GTest CONFIG REQUIRED)
elseif(S11_GTEST_FROM STREQUAL "SUBDIR")
    add_subdirectory("${S11_GTEST_DIR}" gtest EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(googletest)
endif()
```

不管走哪个分支，后面链接时写的都是同一个名字 `GTest::gtest_main`。这正是目标名带来的好处：使用者不用关心库是怎么来的。三种方式各自的运行命令在[第 11 章第 3 节](../../11-frameworks/README.md)，下面讲每一种的含义和取舍。

### 方式一：装好以后 find_package

前提是库已经装在 CMake 找得到的位置，例如先执行过 `brew install googletest`。

这种方式配置最快，因为库是别人编译好的，不占用你的构建时间。它的代价是每个使用工程的人都要先装好这个库，而且大家装的版本可能不一样。还有一个隐患：装好的库是用别人选的编译选项编出来的，和你的工程混用时可能出现[符号与链接](symbols.md)一篇讲过的 ABI 不一致。

它适合体积大、编译慢、版本比较稳定的库。第 11 章的远程调用练习用这种方式取得 Abseil、Protobuf 和 gRPC，因为 gRPC 从源码编译要很长时间。

### 方式二：FetchContent 在配置时取得源码

`FetchContent` 是 CMake 自带的一组命令，使用前要先写 `include(FetchContent)` 把它读进来。

- `FetchContent_Declare(名字 GIT_REPOSITORY 地址 GIT_TAG 版本 ...)` 只是登记，这时什么都不下载。
- `FetchContent_MakeAvailable(名字...)` 才真正去取源码，然后像 `add_subdirectory` 一样读入它的清单。

清单里另外三个词的含义如下。`GIT_TAG` 把版本固定在一个标签上，保证每个人取到同一份源码。`GIT_SHALLOW TRUE` 表示只取这一个版本，不要仓库的全部历史，下载会快很多。`EXCLUDE_FROM_ALL` 表示第三方工程里的目标不进入默认构建，只编译我们真正链接到的那几个。

**这种方式默认会联网。** 第一次配置时，CMake 把源码下载到构建目录的 `_deps` 子目录。删除构建目录以后要重新下载。

**不想联网，或者不能联网时，用一个变量指向本机已有的源码。** 变量名是 `FETCHCONTENT_SOURCE_DIR_` 加上大写的登记名。登记名是 `googletest`，变量就是 `FETCHCONTENT_SOURCE_DIR_GOOGLETEST`。它在配置命令里这样传。

```bash
-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$HOME/cpp-deps/googletest-src"
```

传了这个变量以后，`FetchContent` 直接读这个目录，不再下载，清单一个字都不用改。这是离线环境的标准做法，从零搭工程的第四步已经用过一次。

这种方式适合体积不大、需要和工程用同一套编译选项的库。它的代价是第三方源码要跟着你的工程一起编译，第一次构建会变慢。

### 方式三：add_subdirectory 读本地源码

如果库的源码已经在硬盘上，可以直接把那个目录当作子工程读入。

```cmake
add_subdirectory("${S11_GTEST_DIR}" gtest EXCLUDE_FROM_ALL)
```

第一个参数是源码目录。这个目录在本工程之外，所以必须写第二个参数，指定它的编译结果放在构建目录下的哪个子目录，这里是 `gtest`。

最常见的用法是把第三方源码直接复制进自己的仓库，习惯上放在一个叫 `third_party` 的目录里。这样做的好处是完全不依赖网络和别人的服务器，还可以修改第三方源码；代价是仓库变大，升级第三方库要手工替换文件。

> 📝 **工程经验**：真实工程通常混用这几种方式，按每个库的特点分别选择。Hector 的 `cmake/HectorDeps.cmake` 第 2 到 3 行的注释写明了它的分工：gRPC、protobuf、abseil 用 Homebrew 加 `find_package`，GoogleTest、Google Benchmark、spdlog 用 `FetchContent` 取固定版本。Infinity 则用 vcpkg 统一管理大部分库，同时在 `CMakeLists.txt` 第 328 行用 `add_subdirectory(third_party EXCLUDE_FROM_ALL)` 读入放在仓库里的多个库的源码。vcpkg 的工作方式见[工具链文件和 vcpkg](toolchain.md)。

### 第三方库和新编译器合不来怎么办

quality 清单里还有这样一段。

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(benchmark PRIVATE -Wno-c2y-extensions)
    target_compile_options(benchmark_main PRIVATE -Wno-c2y-extensions)
endif()
```

它处理的是一个真实遇到的问题。用 Homebrew 的 LLVM 编译 Google Benchmark 1.9.4 时，本机报了下面的错，构建失败，报错开头的路径做了缩短。用苹果自带的编译器则没有这个问题。

```text
benchmark.h:1461:30: error: '__COUNTER__' is a C2y extension [-Werror,-Wc2y-extensions]
```

Benchmark 编译自己的源码时，把所有不合标准的写法都当成错误，而新版本的编译器恰好把它头文件里的一个写法判成了扩展。修法是只对 Benchmark 自己的两个目标关掉这一条诊断。`CMAKE_CXX_COMPILER_ID` 是 CMake 识别出的编译器种类，Homebrew 的 LLVM 是 `Clang`，苹果的编译器是 `AppleClang`。

> 📝 **工程经验**：从源码编译第三方库时，升级编译器以后出现新的报错是常事，因为库的作者当时没有见过这个编译器版本。处理的原则是把改动限制在出问题的那一个目标上，不要为了它放松整个工程的检查。Hector 的 `cmake/HectorDeps.cmake` 第 58 到 59 行对同一个问题做了同样的处理，第 56 到 57 行还给 spdlog 单独加了 `-include cstdlib` 来补上新版标准库不再间接提供的声明。

## 把一个路径交给使用者决定

[第 11 章的清单](../../11-frameworks/CMakeLists.txt)里有这样一句。

```cmake
set(LESSON_DEPS "" CACHE PATH "Optional local directory holding googletest-src, benchmark-src and spdlog-src")
```

它依次给出变量名、空的初始值、关键词 `CACHE`、类型和说明文字。带 `CACHE` 的 `set` 创建的是缓存变量，它的值保存在构建目录的 `CMakeCache.txt` 里，使用者可以在配置时用 `-D` 给出。

类型有四种常用的：`PATH` 存一个目录，`FILEPATH` 存一个文件，`BOOL` 是开关，`STRING` 存普通文字。`option(名字 "说明" 默认值)` 其实就是 `BOOL` 类型缓存变量的简写。

如果缓存里已经有这个变量的值，带 `CACHE` 的 `set` 不会覆盖它。想强制覆盖要在末尾加 `FORCE`，Hector 的 `cmake/HectorDeps.cmake` 第 27 行 `set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)` 就是这样写的。

除了 `find_package`，还有三个只找单样东西的命令。`find_program(变量 NAMES clang-tidy)` 找一个可以执行的程序，`find_path(变量 NAMES foo.h)` 找放着某个头文件的目录，`find_library(变量 NAMES foo)` 找一个库文件。它们得到的只是一个路径，不包含头文件路径、依赖关系这些信息，所以能用 `find_package` 时优先用它。

## 协议文件为什么能生成四个文件？

打开 [lookup.proto](../../11-frameworks/rpc/lookup.proto) 和 [rpc 清单](../../11-frameworks/rpc/CMakeLists.txt)。先找 `find_package(Protobuf CONFIG REQUIRED)`。下面用到的 `protobuf_generate` 不是 CMake 自带的命令，它来自 Protobuf 的包配置文件，所以要先找到这个包才能调用。

```cmake
add_library(s11_proto STATIC lookup.proto)
protobuf_generate(TARGET s11_proto LANGUAGE cpp APPEND_PATH)
protobuf_generate(TARGET s11_proto LANGUAGE grpc APPEND_PATH
    GENERATE_EXTENSIONS .grpc.pb.h .grpc.pb.cc
    PLUGIN "protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>")
```

第一行把协议文件列在库里。后两行各调用一次生成助手，`TARGET s11_proto` 让它从这个目标里找到协议文件，再把生成的代码加回这个目标。

第二行的 `LANGUAGE cpp` 生成消息类，文件叫 `lookup.pb.h` 和 `lookup.pb.cc`。`APPEND_PATH` 把协议文件所在的目录告诉协议编译器。

第三行的 `LANGUAGE grpc` 生成调用接口，它需要另一个生成工具，也就是 gRPC 的插件。`GENERATE_EXTENSIONS` 写明会得到哪两种后缀的文件，所以还会出现 `lookup.grpc.pb.h` 和 `lookup.grpc.pb.cc`。`PLUGIN` 把插件的名字和位置交给协议编译器。

插件的位置写成了 `$<TARGET_FILE:gRPC::grpc_cpp_plugin>`。这是一个生成器表达式，它要到生成时刻才被换成插件程序的真实路径。[一份清单里的四个时刻](phases.md)一篇解释了这个时间点。`gRPC::grpc_cpp_plugin` 是一个代表可执行程序的导入目标。

最后，清单用 `target_include_directories` 公开生成文件所在的目录，用 `target_link_libraries` 公开消息库和通信库。这四个文件在构建时才生成，而且放在构建目录里。打开了 `LEARN_RPC` 的构建目录中，先构建 `s11_proto`，再到 `11-frameworks/rpc` 对应的构建子目录去找它们。源目录里看不到这些文件是正常的。

下一篇看 [Hector 怎样亲自写出这条生成规则](projects.md)，或[返回分类](README.md)。
