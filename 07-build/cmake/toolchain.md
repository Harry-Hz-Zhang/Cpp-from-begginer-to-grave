# 十二、工具链文件和 vcpkg

打开 Infinity 的根清单，前 33 行里一条 `add_executable` 都没有，全是在处理一个叫 `CMAKE_TOOLCHAIN_FILE` 的变量，而且这些行都写在 `project()` 的前面。这一篇解释它为什么必须写在那里，以及 Infinity 靠它做成了什么事：让 `find_package(RocksDB CONFIG REQUIRED)` 找到一个系统里根本没有安装的库。

这一篇不要求安装 vcpkg。前半篇有一个本机可以运行的小实验，后半篇是对照 Infinity 清单的阅读。

## 工具链文件是什么

**工具链**指的是把源码变成程序所用的那一整套工具：编译器、链接器，以及它们要去哪里找系统的头文件和库。平时这些都由 CMake 自动探测。

**工具链文件**是一份普通的 CMake 脚本，用来在探测之前先把这些事情定下来。它通过变量 `CMAKE_TOOLCHAIN_FILE` 交给 CMake。最典型的用途是交叉编译，也就是在一种机器上编出给另一种机器运行的程序，这时自动探测到的本机编译器是不合适的。

## 观察它在什么时候被读取

打开 [13-toolchain](../13-toolchain) 目录。[my-toolchain.cmake](../13-toolchain/my-toolchain.cmake) 是一份最小的工具链文件。

```cmake
message(STATUS "[工具链] 正在读取 my-toolchain.cmake")
set(CMAKE_CXX_COMPILER "/usr/bin/clang++")
set(LESSON_FROM_TOOLCHAIN "来自工具链文件")
```

第一行让我们看到它被读取的时刻。第二行选定编译器。第三行设置一个自己起名的变量，用来观察它什么时候变得可见。

[清单](../13-toolchain/CMakeLists.txt)在 `project()` 的前后各打印一次这个变量。

```cmake
message(STATUS "[清单] project() 之前，LESSON_FROM_TOOLCHAIN = [${LESSON_FROM_TOOLCHAIN}]")
project(ToolchainLab LANGUAGES CXX)
message(STATUS "[清单] project() 之后，LESSON_FROM_TOOLCHAIN = [${LESSON_FROM_TOOLCHAIN}]")
message(STATUS "[清单] 选中的编译器是 ${CMAKE_CXX_COMPILER}")
```

先猜四句话的先后顺序，再配置。

```bash
cmake -S 07-build/13-toolchain -B build/toolchain -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/07-build/13-toolchain/my-toolchain.cmake"
```

本机输出的关键几行如下。

```text
-- [清单] project() 之前，LESSON_FROM_TOOLCHAIN = []
-- [工具链] 正在读取 my-toolchain.cmake
-- [工具链] 正在读取 my-toolchain.cmake
-- The CXX compiler identification is AppleClang 21.0.0.21000401
...
-- [清单] project() 之后，LESSON_FROM_TOOLCHAIN = [来自工具链文件]
-- [清单] 选中的编译器是 /usr/bin/clang++
```

这段输出说明了三件事。

第一，工具链文件是在 CMake 执行第一个 `project()` 时读取的，早于 `The CXX compiler identification` 这一行，也就是早于编译器的检测。所以它有机会决定用哪个编译器。

第二，`project()` 之前变量还是空的，之后才有值。**任何想影响工具链的设置，都必须在 `project()` 之前完成。** 这就是 Infinity 把那段代码写在第 33 行之前的原因。

第三，「正在读取」出现了两次。CMake 在检测编译器的过程中会再读一次这份文件，所以工具链文件里不应该写有副作用的命令，只应该设置变量。

再做一次对照：用另一个构建目录配置，这次不传 `CMAKE_TOOLCHAIN_FILE`。

```bash
cmake -S 07-build/13-toolchain -B build/no-toolchain -G Ninja
```

这次没有「工具链」那两行，变量在 `project()` 前后都是空的，选中的编译器是 CMake 自己探测到的 `/usr/bin/c++`。

工具链文件只对最外层的工程起作用，所以这个目录没有并入课程总工程的目标。总工程为它登记了一项测试 `s07_toolchain`，测试时会另开一个构建目录单独配置它。

> 📝 **工程经验**：把编译器和目标平台写进工具链文件，而不是写进主清单，是为了让同一份主清单能用于多种平台，换平台时只换一个文件。Infinity 的 `cmake/toolchains` 目录下有五份工具链文件。其中 `arm64-linux.cmake` 第 4 到 5 行声明目标系统是 Linux、处理器是 aarch64，第 9 到 10 行指定编译器 `clang-20` 和 `clang++-20`，第 17 到 21 行限定只在目标平台的系统目录里查找库和头文件。

## vcpkg 借工具链文件做了什么

**vcpkg** 是微软维护的一个 C++ 库管理工具。它的作用和 Homebrew 类似，也是替你取得并编译第三方库，区别是它可以按工程单独安装，每个工程用自己的一套版本。

vcpkg 接入 CMake 的方式很巧妙：它提供一份工具链文件 `vcpkg.cmake`。按照上面的实验，这份文件会在 `project()` 时被读取。它在那个时刻做三件事。

1. 读取工程根目录的 `vcpkg.json`。这个文件叫清单文件，里面列着工程需要哪些库。
2. 把这些库下载、编译，并安装到**构建目录**下面的 `vcpkg_installed` 子目录。
3. 把这个子目录加入 CMake 查找包的路径。

等到后面的清单执行 `find_package(RocksDB CONFIG REQUIRED)` 时，RocksDB 的包配置文件已经躺在 `vcpkg_installed` 里了。所以系统里没有安装这个库，照样找得到。

本机没有安装 vcpkg，上面三步没有实际运行过。它们是按 vcpkg 清单模式的工作方式写的，下面逐项对照 Infinity 仓库里的文件，这些行号都核对过。

对照 Infinity 的文件，一处一处看。

| 看哪里 | 写了什么 | 说明 |
| --- | --- | --- |
| `CMakeLists.txt` 第 16 到 28 行 | 如果调用者没有传 `CMAKE_TOOLCHAIN_FILE`，就依次尝试环境变量 `CMAKE_TOOLCHAIN_FILE` 和 `VCPKG_ROOT`。 | 目的是找到 `vcpkg.cmake` 的位置。它写在第 33 行的 `project()` 之前。 |
| `vcpkg.json` 第 7 行 | `builtin-baseline` 后面是一串提交编号。 | 它把所有库的版本固定在 vcpkg 仓库的某一次提交上，保证每个人得到相同的版本。 |
| `vcpkg.json` 第 8 行起 | `dependencies` 列表。 | 这就是工程需要的全部第三方库。 |
| `CMakeLists.txt` 第 31 行 | `set(VCPKG_OVERLAY_PORTS ".../ports")` | `ports` 目录里放着 Infinity 自己修改过的库的构建脚本，例如 `ports/rocksdb`。vcpkg 遇到同名的库时优先用这里的版本。 |
| `CMakeLists.txt` 第 133 行 | `set(VCPKG_PROJECT_ROOT "${CMAKE_CURRENT_BINARY_DIR}/vcpkg_installed")` | 证实了库被安装在构建目录里。 |

还有一个词要认识：**三元组**。它是 vcpkg 对「给哪种平台、用哪种方式编译库」的描述。Infinity 的 `cmake/triplets/arm64-linux.cmake` 第 1 到 3 行写着目标处理器是 arm64，库用静态方式链接。

交叉编译时会同时需要两份工具链文件：vcpkg 的那一份，以及真正描述编译器的那一份。可是 `CMAKE_TOOLCHAIN_FILE` 只能填一个。vcpkg 的解决办法是提供变量 `VCPKG_CHAINLOAD_TOOLCHAIN_FILE`，它的意思是「读完我以后，再接着读这一份」。上面那个三元组文件的第 8 行，就用它指向了 `cmake/toolchains/arm64-linux.cmake`。

## 同一个库有三个名字

读 Infinity 的清单时，一个库会以三个不同的名字出现，容易对不上。

| 库 | 在 `vcpkg.json` 里的名字 | `find_package` 里的名字 | 链接时写的目标名 |
| --- | --- | --- | --- |
| Abseil | `abseil`，第 9 行 | `absl`，`CMakeLists.txt` 第 95 行 | `absl::log` 等，`src/CMakeLists.txt` 第 360 行 |
| GoogleTest | `gtest`，第 17 行 | `GTest`，第 105 行 | `GTest::gtest`，第 427 行 |
| RocksDB | `rocksdb`，第 31 行 | `RocksDB`，第 122 行 | `RocksDB::rocksdb`，第 362 行 |
| JSON 库 | `nlohmann-json`，第 23 行 | `nlohmann_json`，第 110 行 | `nlohmann_json::nlohmann_json`，第 364 行 |

第一个名字是包管理工具起的，后两个名字是库的作者在自己的包配置文件里定的。三者之间没有固定的换算规则，只能查库的文档，或者直接去看它安装的包配置文件。[包和生成代码](packages.md)一篇讲了怎样找到并查看这些文件。

本机用的是 Homebrew，没有 vcpkg。Hector 选择 Homebrew 加 `FetchContent` 的组合，Infinity 选择 vcpkg，两种做法的对比也在那一篇里。

下一篇是[命令行速查表](cheatsheet.md)，也可以[返回分类](README.md)。
