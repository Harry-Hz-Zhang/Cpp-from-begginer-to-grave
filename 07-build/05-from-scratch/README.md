# 从空目录搭一个多目录工程

前面几节的清单都是课程总工程的一部分，它们自己没有 `cmake_minimum_required` 和 `project`。这一节换个做法：你在课程目录之外新建一个空文件夹，亲手敲出每一个文件，最后得到一个可以整体带走的工程。它包含一个静态库、一个可执行程序、一个不依赖框架的测试，以及一个用 GoogleTest 写的测试。

本目录里放着的就是做完以后的成品，敲错时可以拿来对照。成品的目录结构如下。

```text
shape-lab/
├── CMakeLists.txt          根清单：全局设置，决定进入哪些子目录
├── include/shape/area.h    公共头文件：给使用这个库的人看
├── src/
│   ├── CMakeLists.txt      定义静态库 shape
│   └── area.cpp            库的实现
├── app/
│   ├── CMakeLists.txt      定义可执行程序 shape_app
│   └── main.cpp
└── tests/
    ├── CMakeLists.txt      定义测试程序
    ├── area_check.cpp      不依赖框架的测试
    └── area_gtest.cpp      用 GoogleTest 写的测试
```

课程总工程里的目标都带着 `s07_` 这样的章号前缀，原因是一个工程里的目标名不能重复，而总工程有几百个目标。这里是你自己的小工程，目标直接叫 `shape`、`shape_app` 就可以。

## 第一步　只有一个程序的工程

先建目录。下面用的是用户主目录下的 `shape-lab`，你可以换成任何一个不在课程目录里的位置。

```bash
mkdir -p ~/shape-lab/app
cd ~/shape-lab
```

新建第一个文件 `CMakeLists.txt`，它是根清单，内容如下。

```cmake
cmake_minimum_required(VERSION 3.28)
project(Shape VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(app)
```

前两行只能写在根清单里，而且必须按这个顺序排在最前面。第一行声明读这份清单至少需要哪个版本的 CMake。第二行给工程起名，并请 CMake 找到一个能用的 C++ 编译器。中间三个 `set` 规定整个工程使用 C++20，它们要写在创建任何目标之前，[清单的语法](../cmake/language.md)一篇解释过原因。最后一行让 CMake 进入 `app` 目录，去读那里的清单。

> 📝 **工程经验**：最低版本要写「你实际用到的功能所需要的版本」，不要照抄本机装的最新版本。版本写得过高，换一台装着旧版 CMake 的机器就会被直接拒绝，哪怕清单里根本没有用到新功能。Hector 的 `CMakeLists.txt` 第 1 行写的是 `3.28...3.31`，因为 3.28 是正式支持 C++20 模块的第一个版本。这份样板也写 3.28，以后加模块时不用再改。

再新建 `app/main.cpp`。

```cpp
#include <iostream>

int main() {
    std::cout << 3 * 4 << '\n';
}
```

最后新建 `app/CMakeLists.txt`，它只有一行。这种放在子目录里的清单不需要再写 `cmake_minimum_required` 和 `project`。

```cmake
add_executable(shape_app main.cpp)
```

现在有三个文件。依次执行下面三条命令。

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/app/shape_app
```

第一条命令的最后一行应该是 `Build files have been written to` 加上 `build` 目录的完整路径。第二条命令显示两步，一步编译，一步链接。第三条命令打印 12。注意程序的位置是 `build/app/shape_app`，构建目录里的层次和源目录是对应的。

## 第二步　把计算搬进一个静态库

现在乘法写在 `main.cpp` 里，测试程序没有办法复用它。我们把它搬进一个库，让应用和测试都来链接。

新建公共头文件 `include/shape/area.h`。先建目录 `mkdir -p include/shape src`。

```cpp
// 这个头文件回答：使用 shape 库的人能调用什么？
#pragma once

namespace shape {
// 这里只有声明。函数体放在 src/area.cpp，整个程序里只有那一份。
int area(int width, int height);
}
```

新建 `src/area.cpp`。

```cpp
// 这个源文件回答：area 到底怎样计算？
#include "shape/area.h"

int shape::area(int width, int height) {
    return width * height;
}
```

新建 `src/CMakeLists.txt`。

```cmake
# 库没有 main。它把 area.cpp 编译以后归档成 libshape.a。
add_library(shape STATIC area.cpp)

# 头文件不在 src 里，所以用工程根目录来定位。
# PUBLIC 表示库自己编译时要用这条路径，链接这个库的目标也会得到它。
target_include_directories(shape PUBLIC "${PROJECT_SOURCE_DIR}/include")
```

`${PROJECT_SOURCE_DIR}` 是 `project()` 所在的目录，也就是 `shape-lab`。子清单里写相对路径时，CMake 会从子清单自己所在的 `src` 算起，而头文件在 `src` 的外面，所以这里借工程根目录来定位。

把 `app/main.cpp` 改成调用库函数。

```cpp
// 这个程序回答：应用怎样使用另一个目录里的库？
#include "shape/area.h"
#include <iostream>

int main() {
    std::cout << shape::area(3, 4) << '\n';
}
```

在根清单里的 `add_subdirectory(app)` 上面加一行 `add_subdirectory(src)`。**先不要改 `app/CMakeLists.txt`**，直接执行 `cmake --build build`。你会看到下面的报错。

```text
app/main.cpp:2:10: fatal error: 'shape/area.h' file not found
    2 | #include "shape/area.h"
      |          ^~~~~~~~~~~~~~
```

库已经建好了，但是应用没有声明自己要用它，所以编译应用时没有人告诉编译器到 `include` 目录里找头文件。在 `app/CMakeLists.txt` 里补上第二行。

```cmake
add_executable(shape_app main.cpp)

# 应用只写了这一行，就同时得到了库的头文件路径和库文件。
target_link_libraries(shape_app PRIVATE shape)
```

再执行 `cmake --build build` 和 `./build/app/shape_app`。构建输出的第一行是 `Re-running CMake...`，这是因为清单变了，Ninja 先让 CMake 重新配置了一次。程序仍然打印 12，同时 `build/src` 目录里多了一个 `libshape.a`。

应用的清单里没有出现 `include` 这个词。头文件路径是库用 `PUBLIC` 公开出来的，谁链接这个库，谁就自动得到它。[三个目标的链条实验](../cmake/targets.md)会专门演示这种传递。

## 第三步　加一个不依赖框架的测试

新建 `tests/area_check.cpp`。先建目录 `mkdir tests`。

```cpp
// 这个测试回答：不用任何框架，怎样告诉 CTest 结果对不对？
#include "shape/area.h"

int main() {
    bool rectangle = shape::area(3, 4) == 12;
    bool zero_width = shape::area(0, 4) == 0;
    // main 返回 0 表示通过，返回其他数字表示失败。
    return rectangle && zero_width ? 0 : 1;
}
```

新建 `tests/CMakeLists.txt`。

```cmake
# 第一种测试：不依赖任何框架，靠 main 的返回值判断成败。
add_executable(shape_check area_check.cpp)
target_link_libraries(shape_check PRIVATE shape)
add_test(NAME shape_check COMMAND shape_check)
```

在根清单末尾加一行 `add_subdirectory(tests)`。**这次故意漏掉一行**，直接执行下面两条命令。

```bash
cmake --build build
ctest --test-dir build
```

构建成功，测试程序也编出来了，可是 CTest 说没有找到测试。

```text
No tests were found!!!
```

`add_test` 没有报任何错，它只是没有被记下来。原因是根清单缺少 `enable_testing()`。把这一行加在三个 `add_subdirectory` 的上面，根清单就成了下面的样子。

```cmake
cmake_minimum_required(VERSION 3.28)
project(Shape VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_subdirectory(src)
add_subdirectory(app)
add_subdirectory(tests)
```

再执行上面两条命令，这次 CTest 列出 `shape_check` 并显示 `100% tests passed`。

也可以把应用本身登记成一项测试，让 CTest 核对它打印的内容。在 `app/CMakeLists.txt` 末尾加两行。

```cmake
add_test(NAME shape_app COMMAND shape_app)
set_tests_properties(shape_app PROPERTIES PASS_REGULAR_EXPRESSION "^12\n$")
```

重新构建并运行 `ctest --test-dir build`，应该看到两项测试都通过。这两种判断方式的区别见[测试和输出](../cmake/tests.md)。

> 📝 **工程经验**：`ctest` 提示 `No tests were found` 时，最常见的原因就是根清单忘了写 `enable_testing()`，或者把它写在了 `add_subdirectory(tests)` 的后面。CMake 只为「这一行之后进入的目录」记录测试。Hector 的 `CMakeLists.txt` 第 39 行把 `enable_testing()` 放在全部四个 `add_subdirectory` 之前，就是为了让任何一个子目录都能登记测试。

**改一处，先猜再运行。** 把 `src/area.cpp` 里的乘号改成加号，重新构建并运行 `ctest --test-dir build --output-on-failure`。先猜两项测试各自的结果。实际结果是两项都失败：`shape_app` 打印了 7，和规则里的 12 不匹配；`shape_check` 的 `main` 返回了 1。做完把加号改回乘号。

## 第四步　引入 GoogleTest

手写 `main` 的测试只能告诉你「有地方错了」。GoogleTest 是一个测试框架，它能给每一项检查起名字，并在失败时报告期望值和实际值。它不是标准库的一部分，所以要先解决「源码从哪里来」。

这里用 CMake 自带的 `FetchContent`。它的做法是：在清单里登记仓库地址和版本号，配置时由 CMake 取得源码，再把这份源码当作子工程一起编译。

新建 `tests/area_gtest.cpp`。

```cpp
// 这个测试回答：同样两项检查，用 GoogleTest 写是什么样子？
#include "shape/area.h"
#include <gtest/gtest.h>

// 这里不写 main。链接的 GTest::gtest_main 已经提供了一个。
TEST(Area, Rectangle) {
    EXPECT_EQ(12, shape::area(3, 4));
}

TEST(Area, ZeroWidth) {
    EXPECT_EQ(0, shape::area(0, 4));
}
```

`TEST` 是框架提供的宏，括号里的两个名字合起来就是用例名，例如 `Area.Rectangle`。`EXPECT_EQ` 要求两个值相等，左边写事先算好的答案，右边写实际调用。

在 `tests/CMakeLists.txt` 末尾追加下面这一段。

```cmake
# 第二种测试：用 GoogleTest 写。只有打开开关才会走进这一段。
if(SHAPE_WITH_GTEST)
    include(FetchContent)                  # 读入 CMake 自带的「取得外部源码」助手。
    set(INSTALL_GTEST OFF)                 # 我们只是使用它，不需要它的安装规则。
    FetchContent_Declare(googletest        # 第一步：登记名字、来源和固定的版本。
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(googletest) # 第二步：配置时取得源码，并把它当作子工程读入。

    add_executable(shape_gtest area_gtest.cpp)
    target_link_libraries(shape_gtest PRIVATE shape GTest::gtest_main)

    include(GoogleTest)                    # 读入 gtest_discover_tests 这条命令。
    gtest_discover_tests(shape_gtest)      # 构建后让测试程序报出每个用例，逐个登记给 CTest。
endif()
```

再在根清单的 `enable_testing()` 上面加一个开关，默认关闭。

```cmake
option(SHAPE_WITH_GTEST "Also build the tests written with GoogleTest" OFF)
```

把这一段放在开关后面有两个好处。第一，不打开开关时，工程的配置完全不需要第三方源码。第二，你可以清楚地控制「什么时候允许 CMake 去取源码」。

### 配置时源码从哪里来

**不加任何额外参数时，CMake 会在配置阶段联网，从 GitHub 下载 GoogleTest。** 命令如下。它需要能访问 GitHub，第一次配置会多花一些时间。下载的源码放在 `build-gtest/_deps/googletest-src`，删掉构建目录以后会重新下载。这条联网路径在编写讲义的机器上没有执行过。

```bash
cmake -S . -B build-gtest -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSHAPE_WITH_GTEST=ON
```

**如果电脑上已经有一份 GoogleTest 源码，可以让 CMake 直接用它，不再下载。** 做法是多传一个变量，名字是 `FETCHCONTENT_SOURCE_DIR_` 加上大写的登记名。清单里登记的名字是 `googletest`，所以变量叫 `FETCHCONTENT_SOURCE_DIR_GOOGLETEST`。

```bash
cmake -S . -B build-gtest -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSHAPE_WITH_GTEST=ON \
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$HOME/cpp-deps/googletest-src"
```

`$HOME/cpp-deps/googletest-src` 要换成你电脑上真实存在的目录，目录里应该能看到 GoogleTest 自己的 `CMakeLists.txt`。本机的做法是把另一个工程以前下载好的 `googletest-src` 整个复制出来。没有现成源码时，可以在有网络的时候执行一次 `git clone --depth 1 --branch v1.17.0 https://github.com/google/googletest.git ~/cpp-deps/googletest-src`，以后所有工程都能离线复用它。

> 📝 **工程经验**：公司内网、飞机上、持续集成机器这些地方经常不能访问 GitHub。`FETCHCONTENT_SOURCE_DIR_<名字>` 让同一份清单在有网和没网的环境里都能用，清单本身一个字都不用改。Hector 的 `tests/build/CMakeLists.txt` 第 23 到 26 行在测试里再次配置工程时，就是用这个变量指向已经下载好的三份源码，并且加上 `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` 彻底禁止联网。

### 构建并运行

用上面任意一种方式配置成功以后，执行下面三条命令。

```bash
cmake --build build-gtest
ctest --test-dir build-gtest
ls build-gtest/_deps
```

构建一共 16 步，其中大部分是在编译 GoogleTest 自己的源码。CTest 的输出如下。

```text
    Start 1: shape_app
1/4 Test #1: shape_app ........................   Passed    0.00 sec
    Start 2: Area.Rectangle
2/4 Test #2: Area.Rectangle ...................   Passed    0.00 sec
    Start 3: Area.ZeroWidth
3/4 Test #3: Area.ZeroWidth ...................   Passed    0.00 sec
    Start 4: shape_check
4/4 Test #4: shape_check ......................   Passed    0.00 sec

100% tests passed out of 4
```

这段输出里有三处要看。

第一，`Area.Rectangle` 和 `Area.ZeroWidth` 各占一行。清单里并没有为它们写 `add_test`，是 `gtest_discover_tests` 在构建结束后启动了一次 `shape_gtest`，让它报出自己有哪些用例，再替你逐个登记。

第二，`tests/area_gtest.cpp` 里没有 `main`，程序却能启动。入口来自链接的 `GTest::gtest_main`。这个带两个冒号的名字是 GoogleTest 的清单提供的目标，我们的清单只是使用它。

第三，`ls` 的结果取决于源码来源。联网下载时 `_deps` 里有 `googletest-src`、`googletest-build`、`googletest-subbuild` 三个目录。用本地源码时只有 `googletest-build`，因为源码留在你指定的位置，这里只放编译结果。

**想看一次「没有源码也不准联网」的报错**，可以用一个新目录执行下面的命令。`FETCHCONTENT_FULLY_DISCONNECTED=ON` 禁止 `FetchContent` 做任何下载。

```bash
cmake -S . -B build-offline -G Ninja -DSHAPE_WITH_GTEST=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON
```

本机的报错如下。源码没有取到，`GTest::gtest_main` 这个目标自然不存在。以后在离线环境里看到这段话，先检查 `FETCHCONTENT_SOURCE_DIR_GOOGLETEST` 指向的目录对不对。

```text
CMake Error at tests/CMakeLists.txt:17 (target_link_libraries):
  Target "shape_gtest" links to:

    GTest::gtest_main

  but the target was not found.
```

`FetchContent` 只是取得第三方库的三种常见方式之一。另外两种方式，以及怎样判断该用哪一种，见[包和生成代码](../cmake/packages.md)。

## 第五步　让命令变短，并把程序装到别处

每次都敲生成器、构建目录和构建类型很麻烦。新建 `CMakePresets.json`，给这组参数起一个名字。

```json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build/${presetName}",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug" }
    }
  ],
  "buildPresets": [
    { "name": "debug", "configurePreset": "debug" }
  ],
  "testPresets": [
    { "name": "debug", "configurePreset": "debug", "output": { "outputOnFailure": true } }
  ]
}
```

以后三条命令都只需要报出预设的名字。构建目录是 `build/debug`。每个字段的含义见[终端参数](../cmake/terminal.md)一篇的预设一节。

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

最后在 `app/CMakeLists.txt` 末尾加一条安装规则。

```cmake
# 安装规则：执行 cmake --install 时，把程序复制到安装目录的 bin 子目录。
install(TARGETS shape_app)
```

重新构建以后执行下面的命令，`--prefix` 后面是安装目录。

```bash
cmake --build --preset debug
cmake --install build/debug --prefix "$HOME/shape-install"
"$HOME/shape-install/bin/shape_app"
```

第二条命令会打印 `Installing:` 加上 `shape-install/bin/shape_app` 的完整路径，第三条命令打印 12。「安装」做的事情就是把构建目录里选定的产物复制到一个干净的目录。试完可以删除 `~/shape-install`。

## 回头看：每一行应该写在哪份清单里

| 写法 | 写在哪里 | 写错位置会怎样 |
| --- | --- | --- |
| `cmake_minimum_required`、`project` | 只写在根清单的最前面。 | 根清单缺少它们时，CMake 会给出警告并且按很旧的规则解释清单。 |
| 三个 `CMAKE_CXX_STANDARD` 相关的 `set` | 根清单里，创建任何目标之前。 | 写在某个目标之后，那个目标就得不到 C++20。 |
| `enable_testing()` | 根清单里，进入测试目录之前。 | `ctest` 报 `No tests were found`。 |
| `add_library`、`add_executable` | 源文件所在目录的清单。 | 写在别处也能用，只是源文件路径要写得更长。 |
| `target_link_libraries` | 使用者所在目录的清单。 | 漏写时使用者找不到头文件，或者链接时找不到函数。 |

三个 `add_subdirectory` 的先后顺序在这个工程里不影响结果。把 `add_subdirectory(app)` 挪到 `add_subdirectory(src)` 的上面，照样能构建，因为 `target_link_libraries` 里写的目标名要等全部清单读完以后才去核对。[配置、生成、构建三个阶段](../cmake/phases.md)一篇会解释这个时间点。

> 📝 **工程经验**：真实工程几乎都是「根清单只做全局设置，每个目录管自己的目标」这种结构，因为每个人改自己目录里的清单，互相不容易冲突。Hector 的 `CMakeLists.txt` 第 40 到 43 行依次进入 `proto`、`src`、`tests`、`bench`，`src/CMakeLists.txt` 再用六行 `add_subdirectory` 进入六个模块目录，结构和这份样板相同，只是多了一层。

## 在课程总工程里怎样验证这份样板

这个目录没有并入课程总工程的目标。总工程为它登记了一项名叫 `s07_from_scratch` 的测试，它每次运行都会另开一个构建目录，把这里当作最外层工程，依次配置、构建，再运行这里的两项测试。在课程根目录执行下面的命令可以单独运行它。

```bash
ctest --test-dir build/study -R '^s07_from_scratch$' --output-on-failure
```

想在 CLion 里使用这份样板，用「文件」菜单的「打开」直接打开 `shape-lab` 目录，CLion 会把它当成一个独立的工程来加载。这一步操作没有在编写讲义时实际验证。

[回到第 7 章](../README.md)
