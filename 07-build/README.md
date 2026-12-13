# 第 7 章　把一个程序拆成几个文件

怎样让好几个程序共用一个函数？这一章先让主程序调用另一个文件里的函数，再让应用和测试共用一份库，然后带你从空目录亲手搭一个完整的工程。最后看 Hector 为什么写 `import`，Infinity 为什么有那么多模块文件。

这一章有一篇主讲义，也就是你正在读的这一篇，另外有十三篇分类讲义和一篇搭工程的讲义。为了不在文件之间迷路，请按下面这张路线表走。每一步读完都回到这里看下一步。

| 步骤 | 读什么 | 做完以后你会什么 |
| --- | --- | --- |
| 1 | [CMake 从哪一行读起](cmake/README.md)，然后是[终端里的参数](cmake/terminal.md)和[清单的语法](cmake/language.md)的前三个实验。 | 能读懂一条配置命令和一份三行的清单。 |
| 2 | 本篇第 1 节，接着读[符号与链接](cmake/symbols.md)。 | 能读懂「未定义」和「重复定义」两种链接报错。 |
| 3 | 本篇第 2 节，接着读[目录、库和目标](cmake/targets.md)。 | 能写一个库，并且会选 `PUBLIC` 和 `PRIVATE`。 |
| 4 | [开关和头文件实验](cmake/options.md)、[测试和输出](cmake/tests.md)、[四个时刻](cmake/phases.md)。 | 知道清单里每条命令在什么时候执行。 |
| 5 | 本篇第 3 节，按[从空目录搭一个多目录工程](05-from-scratch/README.md)动手做一遍。 | 能独立搭出带库、应用和测试的工程。 |
| 6 | [包和生成代码](cmake/packages.md)、[构建类型、检查器和预设](cmake/configs.md)。 | 会引入第三方库，会打开检查器。 |
| 7 | 本篇第 5 节和[模块的构建](cmake/modules.md)。 | 能读懂两个数据库工程里的模块清单。 |

第一遍学习做到第 5 步就可以去学第 8 章，第 6、7 步等到读第 11 章和源码导读之前再补。[工具链文件和 vcpkg](cmake/toolchain.md)、[对照两份数据库清单](cmake/projects.md)两篇是阅读材料，第一遍可以跳过。忘了某个参数时查[命令行速查表](cmake/cheatsheet.md)。

本章有不少「改一处再观察」的实验。每次实验做完，请把改动的文件恢复原样，后面不再逐个提醒。

## 1. 我明明写了函数，为什么还会找不到？

运行 `s07_pair`，屏幕会打印 25。按顺序读下面三处。先在 [main.cpp](01-pair/main.cpp) 找到 `square(5)`。按住 ⌘ 点击函数名，看看 CLion 把你带到声明还是定义。若看到的是分号，再从声明跳到实现。你也可以双击 Shift，输入文件名直接打开。

| 文件 | 它回答哪个问题？ |
| --- | --- |
| [square.h](01-pair/square.h) | 它声明了函数的名字、参数和返回类型。末尾只有分号，调用者已经能检查参数是否合适。 |
| [square.cpp](01-pair/square.cpp) | 它定义了函数，花括号中写了真正的乘法。包含同一份头文件也让编译器能检查声明与定义。 |
| [CMakeLists.txt](01-pair/CMakeLists.txt) | 它把两个源文件都列在同一个目标里，链接器才会收到这两份文件的编译结果。 |

`#include "square.h"` 会在预处理时把头文件的内容原样带进来。引号形式的 `#include` 先在当前文件所在的目录里找，尖括号形式的 `#include <iostream>` 只在系统和清单指定的目录里找。`#pragma once` 让这份头文件在同一个源文件里只展开一次。

编译器每次只处理一个 `.cpp` 文件，把它和它包含进来的全部头文件合在一起编译，得到一个后缀为 `.o` 的**目标文件**。两个源文件就编译两次，得到两个目标文件，它们互相看不到对方的内容。最后由**链接器**把这些目标文件拼成一个程序。

头文件里只放声明，是有原因的。如果把普通函数的定义整段写进头文件，再被两个源文件包含，链接时就会出现两份同名的定义。这个现象在[符号与链接](cmake/symbols.md)一篇里会亲手制造一次。模板的定义通常要让使用者看得到，第 6 章就是这样的例子。

### 亲手让链接失败一次

请在项目根目录打开终端。下面这个实验只会在新建的临时目录存放编译结果。变量 `out` 记住了临时目录的位置，几段命令请在同一个终端运行。

```bash
out="$(mktemp -d)"
clang++ -std=c++20 -E 07-build/01-pair/main.cpp | grep 'int square('
clang++ -std=c++20 -S 07-build/01-pair/square.cpp -o "$out/square.s"
head -20 "$out/square.s"
```

`-E` 让编译器只做预处理，竖线把结果交给 grep 找声明。屏幕能看到 `int square(int x);`。`-S` 让编译器输出汇编文本，里面是给具体处理器的指令。在输出里能找到 `__Z6squarei` 这个名字，它就是 `square` 函数在编译以后的名字，多出来的字符是什么意思，下一篇讲义会解释。参数 `-o` 后面是要生成的文件名。

```bash
clang++ -std=c++20 -c 07-build/01-pair/main.cpp -o "$out/main.o"
clang++ -std=c++20 -c 07-build/01-pair/square.cpp -o "$out/square.o"
clang++ "$out/main.o" -o "$out/pair"
```

`-c` 让编译停在目标文件这一步。两个 `.o` 都已生成。前两条命令都成功，说明编译阶段只要求看到声明，不检查函数的定义在不在。最后一条命令故意只给链接器第一份文件，本机报告如下。

```text
Undefined symbols for architecture arm64:
  "square(int)", referenced from:
      _main in main.o
```

从下往上读这三行。main.o 发出了调用，名字是 square，参数是整数，但链接器没有找到对应实现。补上第二份目标文件，运行结果就会变成 25。

```bash
clang++ "$out/main.o" "$out/square.o" -o "$out/pair"
"$out/pair"
```

报错第一行里的 symbols 译作「符号」。目标文件里到底记了哪些符号，链接器又是怎样配对的，请接着读[符号与链接](cmake/symbols.md)。那一篇会用 `nm` 工具打开这两个目标文件，并且亲手制造另一种链接错误「重复定义」。

> 📝 **工程经验**：看到 `Undefined symbols` 时，问题不在报错的那个文件里，而在「谁应该提供这个函数」。排查顺序是：先看实现所在的源文件有没有写进这个目标的清单；再看该链接的库有没有写进 `target_link_libraries`；最后核对声明和定义的参数类型是否完全一致。真实工程里这类错误多半出在清单上，例如 Hector 的 `src/core/CMakeLists.txt` 第 10 到 19 行逐个列出了九个实现文件，新增一个实现文件却忘了写进这里，就会得到同样的报错。

## 2. 项目变大以后，文件夹、包和库是什么关系？

在 Java 里，读到包名一般能猜出源文件放在哪里。C++ 里要分别回答三个问题。

| 你想知道什么？ | 在 [02-library](02-library) 中看哪里？ |
| --- | --- |
| 编译器到哪里找头文件？ | [清单](02-library/CMakeLists.txt) 把 include 加入搜索路径。代码写 `#include "lesson/distance.h"` 就可以找到 [声明](02-library/include/lesson/distance.h)。 |
| 两个库都定义了同名函数，怎么区分？ | `namespace lesson` 给名字分组。[调用处](02-library/app/main.cpp) 用 `lesson::squared_distance` 指明属于哪一组。目录改名不会自动修改名字空间。 |
| 哪一份代码提供计算？ | [distance.cpp](02-library/src/distance.cpp) 编译后进入静态库。静态库把目标文件归档，链接时可以取出需要的实现。 |

这个练习用 `STATIC` 明确要求生成静态库，文件名是 `libs07_math.a`。库还可以做成动态库，macOS 上的后缀是 `.dylib`，运行程序时还需要能找到它。两种库的差别在[符号与链接](cmake/symbols.md)一篇的最后一节有一个最小对照。

这个目录的结构是真实工程里最常见的一种，四个子目录各有分工。

| 目录 | 放什么 | 谁会读它 |
| --- | --- | --- |
| `include` | 公共头文件，也就是这个库对外的声明。 | 库自己，以及所有使用这个库的人。 |
| `src` | 库的实现文件。 | 只有库自己。 |
| `app` | 带 `main` 的程序入口。 | 最终用户运行的程序。 |
| `tests` | 测试程序。 | 开发者和自动化检查。 |

逐行读 [库的清单](02-library/CMakeLists.txt)。`add_library` 先声明库和它的源文件。`target_include_directories` 把头文件路径交给指定目标。`target_compile_features` 声明使用这个库需要的语言能力。接着分别给应用和测试建目标，再用 `target_link_libraries` 让它们使用这个库。

| 关键字 | 当前目标使用吗？ | 依赖它的目标也能获得这项要求吗？ |
| --- | --- | --- |
| `PRIVATE` | 使用。 | 不作为公开使用要求传递。 |
| `PUBLIC` | 使用。 | 会传递。 |
| `INTERFACE` | 不用于编译自身。 | 会传递。 |

例如，头文件目录写成 PUBLIC 后，应用只要链接这个库，就能找到它的头文件。把它改成 PRIVATE 试一次。库自己能编译，应用却找不到头文件。这张表讲的是编译时的使用要求。静态库内部用到的其他库，不管写哪个词，都仍然要参与最终链接。[目录、库和目标](cmake/targets.md)一篇用三个目标排成一条链，让你亲眼看到「传给下一位」是什么意思。同一篇还会介绍另外几种库：只有头文件的接口库、不打包的对象库，以及代表别人已经编好的库的导入目标。

### 在终端只构建这一节

```bash
cmake -S . -B build/study -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/study --target s07_app s07_check --verbose
./build/study/07-build/02-library/s07_app
ctest --test-dir build/study -R '^s07_(app|check)$' --output-on-failure
```

第一行告诉 CMake，源目录是当前目录，构建目录是 `build/study`，规则交给 Ninja 执行。Debug 为调试保留信息。第二行只构建选定的目标和它们依赖的库，`--verbose` 让你看到具体命令。如果这些目标已经构建过，第二行只会回答没有工作要做，看不到任何命令。这时先运行 `touch 07-build/02-library/src/distance.cpp` 更新文件的修改时间，再构建一次就能看到了。第三行运行应用。第四行让 CTest 运行名字匹配的两项检查。打开[测试文件](02-library/tests/distance_test.cpp)，你能看到相同位置的距离应该为零。

再构建一次，如果输入文件没变，Ninja 会提示没有工作要做。只修改 `app/main.cpp` 中的数字后再构建，观察库的实现是否需要重编。换成修改公共头文件，受影响的源文件会多得多。

> 📝 **工程经验**：公共头文件改一行，所有包含它的源文件都要重新编译，所以工程里会尽量让 `include` 目录里的东西少而稳定，把经常变动的细节留在 `src` 里。这也是 `src` 和 `include` 分成两个目录的实际好处：看一眼文件在哪个目录，就知道改它会波及多少人。

## 3. 自己从空目录搭一遍

前两节都是在读别人写好的清单。能读懂和能写出来之间还有一段距离，这一节把它补上。

请打开[从空目录搭一个多目录工程](05-from-scratch/README.md)，在课程目录以外新建一个空文件夹，按讲义的五步亲手敲一遍。五步分别是：只有一个程序；把计算搬进静态库；加上不依赖任何框架的测试；加上 GoogleTest 测试；最后加上预设和安装规则。每一步结束时工程都能构建和运行，中间还会故意漏写一行 `enable_testing()`，让你见一次 `No tests were found!!!`。

[05-from-scratch](05-from-scratch) 目录里放着做完以后的样子，写不下去的时候可以对照。它是一个独立的工程，有自己的 `project()`，不依赖课程根目录的清单。课程用一项名叫 `s07_from_scratch` 的测试，在一个全新的构建目录里把它完整配置、构建、测试一遍，保证这份样板一直能用。

做完以后，请试着不看讲义回答三个问题：`enable_testing()` 应该写在哪一份清单里，为什么；测试程序为什么链接库而不是把 `area.cpp` 再列一遍；`include` 目录的路径为什么写在库的清单里而不是应用的清单里。答不上来就回到讲义末尾的那张表。

## 4. CMake 是怎样读完整个目录的？

根目录调用 `add_subdirectory(07-build)`，CMake 就进入[本章清单](CMakeLists.txt)，继续读它列出的子目录。分目录能帮助人阅读，目标之间究竟有什么依赖，还要看各自的链接声明。

`set` 给变量赋值，`${变量名}` 取出它的值。`option` 定义一个可以在配置时选择的开关。缓存保存在该构建目录的 `CMakeCache.txt`。换编译器请给它一个新目录，避免继续使用旧选择。

清单里的命令并不都在同一个时刻起作用。`message` 在配置时就打印，`add_executable` 只是登记，要等构建时才真正编译，`add_test` 登记的命令要等运行 `ctest` 才执行。分不清这几个时刻，就会遇到「我明明写了这一行，为什么没有效果」的困惑。[四个时刻](cmake/phases.md)一篇用一个小实验，让每个时刻各打印一句话，你可以看清它们出现的先后。

在 Hector 的 `CMakePresets.json` 里，命名预设把生成器、编译器、构建目录和开关保存到一起。阅读时先看 `inherits` 继承了谁，再看该配置覆盖了什么。Debug 方便查看局部变量，Release 常用于测性能。地址检查器 ASan 可以帮助定位越界访问，UBSan 能报告一部分未定义行为，TSan 用于发现线程间的数据竞争。它们需要相应的编译与链接设置。[构建类型、检查器和预设](cmake/configs.md)一篇准备了三个各有一处错误的小程序，让三种检查器分别报告一次。

本章清单的末尾还有一个开关 `LEARN_MODULES`。传入 `-DLEARN_MODULES=ON` 后，`if` 里的模块练习才会参加构建。请注意，只打开这个开关是不够的：macOS 自带的 Apple Clang 编译器没有附带扫描模块依赖的工具 `clang-scan-deps`，用它配置会直接报错。必须同时用 `-DCMAKE_CXX_COMPILER` 换成 Homebrew 安装的 LLVM 编译器，并且使用一个新的构建目录。下一节给出完整命令和检查办法。

## 5. 直接导入一个 C++20 模块

这一节必须用 Homebrew 安装的 LLVM 编译器，原因在上一节末尾说过：编译模块之前要先扫描「谁导入了谁」，苹果自带的工具链里没有做这件事的工具。先运行第一行命令确认两个文件都在，第二个文件就是扫描工具。如果提示找不到文件，说明本机没有安装 Homebrew 的 LLVM，可以用 `brew install llvm` 安装，也可以先只读源码，直接进入下一章。

```bash
ls /opt/homebrew/opt/llvm/bin/{clang++,clang-scan-deps}
cmake -S . -B build/modules -G Ninja \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ -DLEARN_MODULES=ON
cmake --build build/modules --target s07_import
./build/modules/07-build/03-module/s07_import
```

`build/modules` 是一个新的构建目录。编译器的选择记在缓存里，已经用苹果编译器配置过的 `build/study` 不能中途改用别的编译器。想在 CLion 里运行这个练习，需要另建一份构建配置，步骤写在[模块的构建](cmake/modules.md)里。

先打开 [main.cpp](03-module/main.cpp)。它用 `import lesson.geometry;` 取得一个点和一个函数。坐标 3 和 4 的平方分别是 9 和 16，相加得到 25。

这个模块由四个文件组成，各自的第一行声明了自己的身份。

| 文件 | 开头怎么写 | 它是什么 |
| --- | --- | --- |
| [geometry.cppm](03-module/geometry.cppm) | `export module lesson.geometry;` | 主接口。它宣布模块的名字，使用者导入的就是它。 |
| [point.cppm](03-module/point.cppm) | `export module lesson.geometry:point;` | 公开的分区。冒号后面是模块内部一部分的名字，主接口用 `export import :point` 把它转交给使用者。 |
| [detail.cppm](03-module/detail.cppm) | `module lesson.geometry:detail;` | 内部的分区。开头没有 `export`，只有这个模块自己的文件能导入它。 |
| [geometry.cpp](03-module/geometry.cpp) | `module lesson.geometry;` | 实现文件。函数体写在这里，它用 `import :detail` 取得内部的 `squared` 函数。 |

[构建清单](03-module/CMakeLists.txt)用 `FILE_SET CXX_MODULES` 列出接口文件，构建工具才能安排好先编译谁。公开的两个文件放在 `PUBLIC` 的文件集里，内部分区放在 `PRIVATE` 的文件集里。模块名字里的点只是名字的一部分，不会自动去某个目录找文件。

改一处，先猜再运行：在 `main.cpp` 里加一行 `std::cout << squared(2) << '\n';`。`squared` 定义在内部分区里，你认为 `main.cpp` 能用它吗？构建以后编译器会报告找不到这个名字，因为没有 `export` 的东西不会离开模块。

接口文件编译以后生成了什么，扫描的结果存在哪里，漏写文件集会得到什么报错，`import std;` 又是怎么回事，这些都在[模块的构建](cmake/modules.md)一篇里。

## 读真实工程

这一节第一遍可以跳过，等读源码导读之前再回来。读的时候请打开 Hector 和 Infinity 的仓库，按下面的顺序找到每一处。

**Hector 的根清单 `CMakeLists.txt`。**这份清单只有五十行左右，结构和你在第 3 节搭的样板是同一种。第 1、2 行是 `cmake_minimum_required` 和 `project`。第 4 到 6 行设置 C++20。第 39 行是 `enable_testing()`，它写在根清单里，原因和样板相同：`ctest` 是在构建目录的根部运行的。第 40 到 43 行用四个 `add_subdirectory` 依次进入 `proto`、`src`、`tests`、`bench`。

**Hector 的核心库 `src/core/CMakeLists.txt`。**第 1 行 `add_library(hector_core STATIC)` 声明静态库。第 3 到 9 行的 `PUBLIC FILE_SET CXX_MODULES FILES` 列出六个模块接口文件，其中 `core.cppm` 是主接口，它的第 17 行是 `export module hector.core;`，第 18 到 22 行用五个 `export import` 把分区转交出去。清单第 10 到 19 行的 `PRIVATE` 列出九个实现文件。第 20、21 行的 `target_link_libraries` 把依赖分成 `PUBLIC` 和 `PRIVATE` 两组，可以对照本章第 2 节的表格想一想：为什么 `hector_storage` 是 `PUBLIC`，而 `spdlog::spdlog` 是 `PRIVATE`。

**Hector 的测试清单 `tests/CMakeLists.txt`。**第 3 行声明测试程序，第 4 到 6 行链接被测的库和 `GTest::gtest_main`，第 21 行的 `gtest_discover_tests` 把程序里的每个测试用例登记给 CTest。这三处和样板第四步写的是同样的三条命令。

**Infinity 的模块写法。**Infinity 把几乎全部代码放进一个很大的模块 `infinity_core`，每个源文件是它的一个分区。打开 `src/storage/buffer/buffer_manager.cppm`，第 15 行是 `export module infinity_core:buffer_manager;`，第 17 到 19 行用 `import :file_worker;` 这样的写法导入同一个模块的其他分区，第 21 行是 `import std;`。它的 `src/CMakeLists.txt` 第 238 行声明 `infinity_core` 库，第 254 行用 `FILE_SET core_cxx_modules TYPE CXX_MODULES FILES` 交出模块文件，文件集的名字是自己起的，和 `03-module` 里的 `s07_internal` 是同一种写法。

想系统地对照两份清单，请读[对照两份数据库清单](cmake/projects.md)。需要核对编译器支持范围时，请读 [CMake 的 C++ 模块说明](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html)。

## 本章小结

1. **必须掌握**：编译器每次只编译一个源文件，得到一个目标文件；链接器再把目标文件拼成程序。编译只需要看到声明，链接才需要找到定义。
2. **必须掌握**：`Undefined symbols` 表示有人调用却没人提供，先检查实现文件和库有没有写进清单；`duplicate symbol` 表示同一个定义出现了两份，先检查头文件里有没有不带 `inline` 的函数定义。
3. **必须掌握**：一个工程由若干目标组成。`add_executable` 和 `add_library` 声明目标，`target_include_directories` 和 `target_link_libraries` 描述目标需要什么。
4. **必须掌握**：`PRIVATE` 表示只有自己用，`INTERFACE` 表示只有使用者用，`PUBLIC` 表示两者都用。头文件里包含了别的库的头文件，这个依赖就应该是 `PUBLIC`。
5. **必须掌握**：配置、构建、测试是三条不同的命令。`cmake -S . -B 目录` 负责配置，`cmake --build 目录` 负责构建，`ctest --test-dir 目录` 负责测试。忘了写 `enable_testing()` 是 `No tests were found!!!` 最常见的原因。
6. **必须掌握**：缓存记住了编译器和各种开关。换编译器要换一个新的构建目录。
7. **理解即可**：静态库在链接时被复制进程序，动态库在运行时才被加载。Debug 不优化并且带调试信息，Release 打开优化并且关掉 `assert`。
8. **理解即可**：三种检查器分别查内存越界、未定义行为和数据竞争，编译和链接两处都要加参数。预设文件把一组配置参数存成一个名字。
9. **理解即可**：C++20 模块在编译前要先扫描导入关系，所以本机要用 Homebrew 的 LLVM 加 Ninja。模块接口文件要通过 `FILE_SET CXX_MODULES` 交给 CMake。
10. **第一遍可以跳过**：工具链文件、vcpkg、`import std`、对象库，以及两份数据库清单的逐行对照。

## 动手练习

1. **给样板加一个函数。**在你自己搭的样板工程里，给库增加一个计算矩形周长的函数 `perimeter`，声明写进公共头文件，实现写进 `area.cpp`，再给两种测试各补一条检查。构建并运行 `ctest`，全部通过才算完成。做的时候留意一件事：你有没有改动任何一份 `CMakeLists.txt`？想一想为什么不需要。
2. **制造并修好两种链接错误。**在样板工程里新建 `src/perimeter.cpp` 放周长函数的实现，但是先不把它写进 `src/CMakeLists.txt`。构建，读懂报错。把它写进清单以后，再把函数的定义整段复制到公共头文件里，构建，读懂第二种报错。最后恢复成正确的写法。
3. **把链条加长。**仿照 [06-visibility](06-visibility)，在样板工程里再加一个库 `unit`，让 `shape` 的实现文件使用它，应用不直接使用它。先判断 `shape` 链接 `unit` 时应该写 `PRIVATE` 还是 `PUBLIC`，再用实验验证：让应用的 `main.cpp` 尝试包含 `unit` 的头文件，看两种写法下分别能不能编译。
4. **用检查器抓一个错误。**在样板工程的 `area_check.cpp` 里故意声明一个三个元素的数组并读取第四个元素。先正常构建运行一次，再按[构建类型、检查器和预设](cmake/configs.md)的写法给这个目标加上地址检查器，重新构建运行，对比两次的输出。
5. **读一份陌生的清单。**这一题第一遍可以跳过。打开 Hector 的 `tests/CMakeLists.txt`，不运行任何命令，回答：它声明了几个可执行文件？`hector_tests` 链接了哪些 Hector 自己的库？如果想只运行名字里带 `Metric` 的测试，命令应该怎么写？

## 自测题

1. `main.cpp` 包含了 `square.h` 并调用了 `square(5)`，清单里只写了 `add_executable(app main.cpp)`。编译会失败还是链接会失败？为什么？

<details>
<summary>答案</summary>

链接会失败。编译 `main.cpp` 时编译器看到了头文件里的声明，这已经足够检查调用是否合法，所以编译成功。`square.cpp` 没有写进清单，没有人编译它，链接器找不到 `square(int)` 的定义，报告 `Undefined symbols`。
</details>

2. 库 `B` 的公共头文件里写了 `#include "a/a.h"`，`a.h` 属于库 `A`。`B` 链接 `A` 时应该写 `PRIVATE` 还是 `PUBLIC`？写错了会怎样？

<details>
<summary>答案</summary>

应该写 `PUBLIC`。使用 `B` 的程序包含 `B` 的头文件时，也会间接包含 `a/a.h`，所以它也需要 `A` 的头文件目录。写成 `PRIVATE` 的话，`B` 自己能编译，使用 `B` 的程序却会报告找不到 `a/a.h`。
</details>

3. 运行 `ctest --test-dir build/study` 得到 `No tests were found!!!`，但清单里明明写了 `add_test`。请说出两个可能的原因。

<details>
<summary>答案</summary>

第一个原因是没有调用 `enable_testing()`，或者只在某个子目录的清单里调用了它。`ctest` 在构建目录的根部找测试登记文件，所以这一行要写在根清单里，并且写在进入测试目录的 `add_subdirectory` 之前。第二个原因是 `--test-dir` 指向的不是刚才配置的那个构建目录。另外，用 `-R` 筛选时正则没有匹配到任何名字，也会得到同样的提示。
</details>

4. 你已经用苹果自带的编译器配置过 `build/study`。现在想改用 Homebrew 的 LLVM，于是对同一个目录运行了带 `-DCMAKE_CXX_COMPILER=...` 的配置命令。这样做有什么问题？正确的做法是什么？

<details>
<summary>答案</summary>

编译器的选择以及随后探测到的一系列结果都记在这个目录的缓存里，中途更换会让缓存里的旧结果和新编译器对不上。正确的做法是换一个新的构建目录，例如 `build/modules`，在第一次配置时就指定编译器。
</details>

5. 为什么只加 `-DLEARN_MODULES=ON`、仍然用苹果自带的编译器，配置就会失败？

<details>
<summary>答案</summary>

模块的编译有先后顺序：导入某个模块之前，这个模块的接口文件必须先编译好。构建工具需要在编译前扫描所有源文件，找出谁导入了谁。苹果自带的工具链没有提供扫描工具 `clang-scan-deps`，CMake 无法安排顺序，于是报错。Homebrew 的 LLVM 带有这个工具。
</details>
