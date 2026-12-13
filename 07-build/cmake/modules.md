# 十、C++20 模块是怎样被构建出来的

Hector 的源文件里写的是 `import hector.core;`，Infinity 的源文件里写的是 `import std;`。它们都没有用 `#include` 来引入自己工程的代码。这种写法叫 C++20 模块。模块对构建工具提出了一个头文件时代没有的要求，这一篇先让你看见这个要求，再讲 CMake 怎样满足它。

## 先看只打开开关会发生什么

第 7 章的模块练习放在 [03-module](../03-module) 目录，由开关 `LEARN_MODULES` 控制。如果只打开开关，仍然使用苹果自带的编译器，配置会在生成时刻失败。

```bash
cmake -S . -B build/modules-apple -G Ninja -DLEARN_MODULES=ON
```

本机的报错如下。

```text
CMake Error in 07-build/03-module/CMakeLists.txt:
  The target named "s07_geometry" has C++ sources that may use modules, but
  the compiler does not provide a way to discover the import graph
  dependencies.  See the cmake-cxxmodules(7) manual for details.  Use the
  CMAKE_CXX_SCAN_FOR_MODULES variable to enable or disable scanning.
```

这段话的意思是：这个目标的源文件用到了模块，但是当前的编译器没有提供「找出谁导入了谁」的办法。要读懂它，得先知道模块为什么需要这一步。

## 为什么模块必须先扫描

用头文件时，每个 `.cpp` 都可以单独编译，先编哪个都行，因为 `#include` 只是把文字贴进来。

模块不一样。编译器编译一个模块的接口文件时，会顺便生成一份**二进制模块接口文件**，英文缩写是 BMI。它记录了这个模块公开了哪些名字，Clang 生成的这种文件后缀是 `.pcm`。别的源文件写 `import lesson.geometry;` 时，编译器不再去读源码，而是直接读这份 `.pcm`。

于是出现了顺序问题：编译 `main.cpp` 之前，`lesson.geometry` 的 `.pcm` 必须已经存在。构建工具光看文件名，看不出哪个文件提供了哪个模块，也看不出谁导入了谁。所以它要在正式编译之前，先把每个源文件快速读一遍，只找 `export module` 和 `import` 这几行。这一步叫**依赖扫描**，Clang 配套的扫描工具叫 `clang-scan-deps`。

苹果自带的工具链里没有这个工具，CMake 也不认为它能扫描模块，所以才有上面的报错。Homebrew 的 LLVM 带着完整的工具。

## 换用 Homebrew 的 LLVM

先检查本机有没有它。

```bash
brew list --versions llvm
ls /opt/homebrew/opt/llvm/bin/clang++ /opt/homebrew/opt/llvm/bin/clang-scan-deps
```

第一条命令在已经安装时打印一行版本号，例如本机是 `llvm 23.1.5_1`。第二条命令列出两个文件。如果第一条命令什么都没打印，说明没有安装，需要先执行 `brew install llvm`。安装会下载一个比较大的软件包，请自己决定是否安装。没有它也可以先读完这一篇的讲解，只是不能运行。

然后用一个**新的构建目录**配置，并在第一次配置时就指定编译器。

```bash
cmake -S . -B build/modules -G Ninja \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ -DLEARN_MODULES=ON
cmake --build build/modules --target s07_import
./build/modules/07-build/03-module/s07_import
```

程序打印 25。编译器的选择记在构建目录的缓存里，一个已经用苹果编译器配置过的目录不能中途换编译器，所以要用新目录。

> 📝 **工程经验**：模块工程通常把编译器和生成器都固定下来，因为「能不能扫描模块」取决于这两样东西的组合，换一种组合可能连配置都过不了。Hector 的 `CMakePresets.json` 第 12 行固定用 Ninja，第 15 行固定用 `/opt/homebrew/opt/llvm/bin/clang++`。Infinity 的 `CMakeLists.txt` 第 40 到 42 行更直接，发现生成器不是 Ninja 就用 `message(FATAL_ERROR ...)` 中止配置。

### 在 CLion 里新建一个使用这套编译器的配置

CLion 默认的 Debug 配置使用苹果的编译器，所以在 CLion 里直接打开 `03-module/main.cpp`，会看到「此文件不属于任何项目目标」。做法是保留原来的 Debug，另外新建一份配置。

1. 打开「设置」，进入「构建、执行、部署」下面的「CMake」。
2. 点配置列表上方的加号，把新配置命名为 `Modules`，构建类型选 Debug。
3. 在「构建目录」里填 `cmake-build-modules`，让它和原来的目录分开。
4. 在「CMake 选项」里追加下面这一行，然后点「应用」。

```text
-DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ -DLEARN_MODULES=ON
```

等配置结束以后，在右上角把当前配置切换成 `Modules`，就能找到 `s07_import`。这几步操作是按 [CLion 的构建配置讲义](../../01-clion/debugging.md)里的窗口写的，编写讲义时只用终端验证了同样的两个参数，没有在 CLion 界面里实际点过一遍。

## 一个模块由哪几种文件组成

打开 [03-module](../03-module) 目录，里面有五个文件。

| 文件 | 开头的声明 | 它是什么 |
| --- | --- | --- |
| [geometry.cppm](../03-module/geometry.cppm) | `export module lesson.geometry;` | **主接口单元**。它决定整个模块对外公开什么，每个模块有且只有一个。 |
| [point.cppm](../03-module/point.cppm) | `export module lesson.geometry:point;` | **接口分区**。冒号后面是分区名。它是模块的一部分，自己也公开了内容。 |
| [detail.cppm](../03-module/detail.cppm) | `module lesson.geometry:detail;` | **内部分区**。没有 `export`，只有这个模块自己的文件能导入它。 |
| [geometry.cpp](../03-module/geometry.cpp) | `module lesson.geometry;` | **实现单元**。它属于这个模块，负责写函数体，不公开任何新东西。 |
| [main.cpp](../03-module/main.cpp) | `import lesson.geometry;` | 模块的使用者，它不属于这个模块。 |

把一个大模块拆成几个分区，是为了让每个文件只管一件事，而使用者仍然只需要写一行 `import`。主接口里的 `export import :point;` 表示「把 `point` 分区公开的内容，当作整个模块公开的内容」。所以 `main.cpp` 只导入了 `lesson.geometry`，就能使用定义在分区里的 `Point`。

内部分区则相反。`geometry.cpp` 用 `import :detail;` 拿到了里面的 `squared` 函数，但是主接口没有把它转交出去，`main.cpp` 看不到 `squared`。

模块名里的点只是名字的一部分，`lesson.geometry` 不会让编译器去 `lesson/geometry` 目录里找文件。哪个文件提供哪个模块，完全由构建清单和扫描结果决定。

> 📝 **工程经验**：两个真实工程都用「一个主接口加多个分区」来组织大模块，因为这样可以把上千行的接口拆成几个文件分别维护，使用者却感觉不到。Hector 的 `src/core/core.cppm` 第 17 行声明 `export module hector.core;`，第 18 到 22 行连续五句 `export import`，把 `:api`、`:columns`、`:query`、`:table`、`:wal_codec` 五个分区公开出去；实现单元 `src/core/table_impl.cpp` 第 26 行写的是 `module hector.core;`。Infinity 把整个核心库做成一个模块 `infinity_core`，例如 `src/storage/buffer/buffer_manager.cppm` 第 15 行是 `export module infinity_core:buffer_manager;`。

## 清单怎样告诉 CMake 哪些是模块文件

打开 [03-module 的清单](../03-module/CMakeLists.txt)，核心是 `target_sources` 这一条命令。

```cmake
add_library(s07_geometry STATIC)
target_sources(s07_geometry
    PUBLIC FILE_SET CXX_MODULES FILES geometry.cppm point.cppm
    PRIVATE FILE_SET s07_internal TYPE CXX_MODULES FILES detail.cppm
    PRIVATE geometry.cpp)
```

**文件集**是 CMake 给一组同类文件起的名字。带 `export module` 或者分区声明的文件，都必须放进类型为 `CXX_MODULES` 的文件集，CMake 才会为它们安排扫描和 `.pcm` 的生成。完整的写法是下面这样。

```text
<范围> FILE_SET <文件集的名字> TYPE CXX_MODULES FILES <文件...>
```

第二行写的是 `FILE_SET CXX_MODULES`，没有 `TYPE`。这是一种简写：当文件集的名字恰好等于类型名时，`TYPE` 可以省略。第三行给文件集起了一个自己的名字 `s07_internal`，这时就必须写 `TYPE CXX_MODULES`，否则 CMake 不知道里面放的是什么。

开头的范围词决定谁能导入这些模块。

- `PUBLIC` 文件集里的模块，库自己能用，链接这个库的目标也能导入。
- `PRIVATE` 文件集里的模块，只有库自己的源文件能导入。

第四行的 `PRIVATE geometry.cpp` 没有 `FILE_SET`。实现单元不提供任何可以被导入的东西，所以它是普通源文件，不用放进文件集。

**改一处，先猜再运行。** 把第三行改成 `PRIVATE detail.cppm`，也就是忘了把它放进文件集，然后执行 `cmake --build build/modules --target s07_import`。本机的报错如下。扫描发现这个文件提供了一个分区，却在任何模块文件集里都找不到它。看完把清单改回原样。

```text
CMake Error: Output 07-build/03-module/CMakeFiles/s07_geometry.dir/detail.cppm.o provides the `lesson.geometry:detail` module but it is not found in a `FILE_SET` of type `CXX_MODULES`
```

> 📝 **工程经验**：把只给内部使用的分区放进私有文件集，是为了防止别的库依赖上内部细节，以后想改内部实现时不用顾虑外面的人。Hector 的 `src/index/CMakeLists.txt` 第 3 到 7 行是公开的默认文件集，第 8 行是 `PRIVATE FILE_SET index_private TYPE CXX_MODULES FILES top_k.cppm hnsw/int8.cppm`，其中 `top_k.cppm` 的声明正是没有 `export` 的 `module hector.index:top_k;`。Infinity 的 `src/CMakeLists.txt` 第 252 到 254 行给核心库的公开文件集起名 `core_cxx_modules`，第 414 到 416 行给单元测试的私有文件集起名 `ut_cxx_modules`。

## 亲眼看扫描、排序和生成的文件

修改一个模块文件，让构建重新走一遍。`touch` 只更新文件的修改时间，不改内容。

```bash
touch 07-build/03-module/point.cppm
cmake --build build/modules --target s07_import
```

本机输出八步，下面是前五步，路径做了缩短。

```text
[1/10] Scanning .../03-module/point.cppm for CXX dependencies
[2/10] Generating CXX dyndep file 07-build/03-module/CMakeFiles/s07_geometry.dir/CXX.dd
[3/8] Building CXX object 07-build/03-module/CMakeFiles/s07_geometry.dir/point.cppm.o
[4/8] Building CXX object 07-build/03-module/CMakeFiles/s07_geometry.dir/geometry.cppm.o
[5/8] Building CXX object 07-build/03-module/CMakeFiles/s07_geometry.dir/geometry.cpp.o
```

第一步是扫描。第二步把扫描结果汇总成一份顺序表。从第三步开始才是真正的编译，而且顺序是排好的：先编 `point` 分区，再编导入了它的主接口，然后才是实现单元。主接口和使用者 `main.cpp` 没有被改动，也被重新编译了，因为它们读的 `.pcm` 变了。

再看构建目录里留下了什么。

```bash
ls build/modules/07-build/03-module/CMakeFiles/s07_geometry.dir | grep -E 'pcm|modmap|ddi$|dd$'
```

| 后缀 | 一个例子 | 它是什么 |
| --- | --- | --- |
| `.ddi` | `geometry.cpp.o.ddi` | 一个源文件的扫描结果，里面写着它提供哪个模块、需要哪些模块。 |
| `.dd` | `CXX.dd` | 整个目标的扫描结果汇总，Ninja 靠它决定编译顺序。 |
| `.pcm` | `lesson.geometry-point.pcm` | 二进制模块接口文件，三个带接口或分区声明的文件各有一个。 |
| `.modmap` | `geometry.cpp.o.modmap` | 交给编译器的对照表，告诉它每个模块名对应哪个 `.pcm`。 |

用 `cat` 打开 `geometry.cpp.o.modmap`，能看到三行 `-fmodule-file=`，每一行把一个模块名对到一个 `.pcm` 文件。编译器正是靠这张表找到 `import :detail;` 要读的文件。

## import std 是什么

`import std;` 把整个 C++ 标准库当作一个模块导入，用来代替一长串 `#include <vector>`、`#include <string>`。它是 C++23 的功能。

标准库的模块同样需要先编译成 `.pcm`，所以 CMake 得知道标准库的模块源文件在哪里。这份信息由标准库自带的一个 JSON 文件提供。下面是一个可以在本机运行的最小实验，它放在临时目录里，不属于课程工程。

```bash
lab="$(mktemp -d)"
printf 'import std;\nint main() { std::println("{}", 3 * 4); }\n' > "$lab/main.cpp"
printf '%s\n' 'cmake_minimum_required(VERSION 3.30)' 'project(StdLab LANGUAGES CXX)' \
  'set(CMAKE_CXX_STANDARD 23)' 'set(CMAKE_CXX_MODULE_STD ON)' 'add_executable(hello main.cpp)' > "$lab/CMakeLists.txt"
cmake -S "$lab" -B "$lab/out" -G Ninja \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ \
  -DCMAKE_CXX_STDLIB_MODULES_JSON=/opt/homebrew/opt/llvm/lib/c++/libc++.modules.json
cmake --build "$lab/out"
"$lab/out/hello"
```

程序打印 12。清单里的 `set(CMAKE_CXX_MODULE_STD ON)` 请 CMake 为目标准备标准库模块。命令行上的 `CMAKE_CXX_STDLIB_MODULES_JSON` 指向那份 JSON 文件。去掉这个参数再配置，本机在构建时报 ``Could not find `libc++.modules.json` resource``。

带着这个实验去读 Infinity 的根清单。

- 第 38 行 `set(CMAKE_CXX_MODULE_STD ON)` 和实验里的写法相同。
- 第 7 到 13 行按 CMake 的版本设置 `CMAKE_EXPERIMENTAL_CXX_IMPORT_STD`。在 Infinity 支持的那些 CMake 版本里，这项功能还带着实验标记，必须填入与版本对应的一串编号才能打开。本机的 CMake 4.5.0 不设置这个变量也能完成上面的实验。
- `scripts/ymake.sh` 第 253 行传入 `-DCMAKE_CXX_STDLIB_MODULES_JSON`，和实验里的命令行参数是同一个。

Hector 没有使用 `import std`，它的模块文件仍然用 `#include` 引入标准库头文件。

下一篇是[构建类型、检查器和预设](configs.md)，也可以[返回分类](README.md)。需要核对编译器的支持范围时，请读 [CMake 的 C++ 模块说明](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html)。
