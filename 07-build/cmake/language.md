# 二、清单里的括号、引号和变量

看到 `set(CMAKE_CXX_STANDARD 20)`，先把它读成一句话。**请把名字叫 `CMAKE_CXX_STANDARD` 的变量设成 20。** 括号前是命令，括号里是交给它的参数。这里有两个参数，之间留空格，不加逗号，行尾也不用分号。

## 先把根目录前五条读完

打开[总清单](../../CMakeLists.txt)。`#` 在引号外可以开始一行注释。命令名不区分大小写，课程统一用小写。变量名区分大小写。`VERSION` 这样的关键词按文档中的拼写写，换行和缩进只是为了让你看清参数分组。

| 清单原文 | 这行为什么放在这里？ |
| --- | --- |
| `cmake_minimum_required(VERSION 4.4)` | 先检查 CMake 版本，并确定按哪一代命令行为解释工程。CMake 版本和 C++ 标准是两个数字。 |
| `project(Cpp-from-begginer-to-grave)` | 创建工程。省略 `LANGUAGES` 时默认启用 C 和 C++。只用 C++ 可以写 `project(Demo VERSION 1.2.0 LANGUAGES CXX)`。这里的 1.2.0 是自己的软件版本。 |
| `set(CMAKE_CXX_STANDARD 20)` | 随后创建 C++ 目标时，用它初始化目标的 `CXX_STANDARD` 属性。 |
| `set(CMAKE_CXX_STANDARD_REQUIRED ON)` | 如果编译器无法选择要求的标准，不能自行退到较低版本。 |
| `set(CMAKE_CXX_EXTENSIONS OFF)` | 请求标准模式。以常见 Clang 参数为例，通常会看到 `-std=c++20`，而开启扩展时可能看到 `-std=gnu++20`。 |

**第一行的版本号该写多少？** 写「清单实际用到的功能所需要的最低版本」。课程写 4.4，只是因为 CLion 新建工程时填的就是本机的版本，课程用到的功能里要求最高的是 C++20 模块，它需要 3.28。版本写得过高有实际的代价：换到一台 CMake 版本较低的机器上，配置的第一行就会被拒绝。这一行还可以写成区间，例如 Hector 的 `cmake_minimum_required(VERSION 3.28...3.31)`，意思是至少需要 3.28，并且按 3.31 那时候的行为来解释清单。

这三个 `set` 放在创建目标之前很重要。先创建一个目标，再改默认值，已有目标不会跟着重新初始化。改某一个已有目标时可以写 `set_target_properties(demo PROPERTIES CXX_STANDARD 20)`，前提是 `demo` 已经存在。

## 实验一，引号为什么会影响参数个数？

在总工程根目录执行 `cmake -P 07-build/cmake/words.cmake`。`-P` 直接执行一份脚本，适合试变量和循环。`project`、`add_executable` 这样的工程命令要在正常配置过程中使用。

读 [words.cmake](words.cmake) 时先看下面三句。中间定义的 `count_words` 只是一个能报告自己收到几个参数的函数。

```cmake
set(names "red apple" pear)
count_words("${names}")
count_words(${names})
```

第一行保存两个元素。第一个元素里有一个空格，第二个元素是 `pear`。CMake 在变量里用分号分开它们，所以 `message(STATUS "内容是 ${names}")` 会显示 `-- 内容是 red apple;pear`。`STATUS` 让这句话作为普通进度信息出现。

| 传进去的写法 | 函数收到什么？ | `ARGC` 是多少？ |
| --- | --- | --- |
| `"${names}"` | 一整个 `red apple;pear`。 | 1 |
| `${names}` | 分号把列表分成 `red apple` 和 `pear`，前者中间的空格还在。 | 2 |
| `names` | 这五个字母本身。 | 1 |

`set(names ...)` 需要的是变量名，`${names}` 才会读出值。对一个路径，通常写 `"${dir}/main.cpp"`。对一串源文件，常写 `add_executable(demo ${files})`。想单看一个值，就在相关行后加 `message(STATUS "dir=[${dir}]")`，重新配置，两个方括号紧挨着说明展开后为空。`message(FATAL_ERROR "原因")` 会报错并中止当前配置，平时观察数值用 `STATUS` 就够了。

## 实验二，从名单里去掉 `test.cpp`，磁盘上的文件会消失吗？

执行 `cmake -P 07-build/cmake/list.cmake`，打开 [list.cmake](list.cmake)。这里的 `files` 只保存几个文件名。脚本不会读写这些文件，你也不用预先创建它们。

| 执行哪句？ | 名单有什么变化？ |
| --- | --- |
| `set(files main.cpp distance.cpp)` | 名单里有两个名字。 |
| `list(APPEND files test.cpp)` | 在末尾加上第三个名字。 |
| `list(FILTER files EXCLUDE REGEX "^test[.]cpp$")` | 只划掉名字恰好是 `test.cpp` 的一项。`INCLUDE` 则只保留匹配项。 |
| `list(LENGTH files size)` | 数完后把 2 放进变量 `size`，原名单不变。 |
| `foreach(file IN LISTS files)` | 第一次把 `main.cpp` 交给 `file`，第二次交给它 `distance.cpp`。每次都执行到 `endforeach()`。 |

注意 `IN LISTS` 后面写列表变量名。要直接写几个值，用 `foreach(file IN ITEMS main.cpp distance.cpp)`。把脚本里的 `EXCLUDE` 暂时改成 `INCLUDE`，再运行会看到「还剩 1 个文件」和「编译 test.cpp」。这里的「编译」是 `message` 打印的文字，脚本没有启动编译器。最后改回去。对应的测试叫 `s07_files`，上一个脚本的测试叫 `s07_words`。

## 实验三，为什么函数改了行数，外面还是 4？

执行 `cmake -P 07-build/cmake/scope.cmake`。打开 [scope.cmake](scope.cmake)，先遮住最后一行。`function(take_two)` 到 `endfunction()` 只是记下做法，执行到 `take_two()` 才真正开始工作。

1. 外面先设 `rows=4`。函数可以读到 4。脚本中真正赋值的写法是 `set(rows 4)`。
2. 函数内执行 `set(rows 2)`，从此在函数里读到 2。
3. `set(picked "${rows}" PARENT_SCOPE)` 把 2 写进上一层名为 `picked` 的变量。这一步没有给当前函数创建同名的局部变量。
4. 函数结束，外面的 `rows` 仍是 4，于是打印「总共 4 行，选出 2 行」。这就是测试 `s07_scope` 检查的内容。

如果去掉 `PARENT_SCOPE`，函数内的 `picked` 随函数结束消失，结果会变成「选出 行」。试完记得恢复。`add_subdirectory` 进入子目录时也有自己的变量范围。`include(文件路径)` 则直接在调用位置读另一份脚本，脚本里的普通赋值在这里看得到。`macro` 和 `function` 也有这个差别，宏没有单独的变量作用域。

## 实验四，不写文件名，让 CMake 自己去找源文件

前面的清单都把源文件名一个一个写出来。还有一种写法是用通配符让 CMake 到目录里去找。打开 [11-glob 的清单](../11-glob/CMakeLists.txt)，关键是这两行。

```cmake
file(GLOB_RECURSE s07_glob_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_executable(s07_glob ${s07_glob_sources})
```

`file(GLOB_RECURSE 变量 模式...)` 在配置时刻按模式找文件，把找到的完整路径放进变量。`GLOB_RECURSE` 会连子目录一起找，只写 `GLOB` 则不进子目录。星号代表任意一段文字，所以 `src/*.cpp` 匹配 `src` 下所有以 `.cpp` 结尾的文件。

这个实验要改动目录里的文件，所以先复制一份到临时目录再做。

```bash
lab="$(mktemp -d)" && cp -R 07-build/11-glob/. "$lab/"
cmake -S "$lab" -B "$lab/out" -G Ninja
cmake --build "$lab/out" && "$lab/out/s07_glob"
```

配置时打印 `通配符找到 2 个源文件`，程序打印 `源文件数=2 one()=1`。

**现在新增一个源文件，然后只执行构建，不重新配置。** 先猜新文件会不会被编译。

```bash
printf 'int two() {\n    return 2;\n}\n' > "$lab/src/two.cpp"
cmake --build "$lab/out" && "$lab/out/s07_glob"
```

本机输出的开头如下，路径做了缩短。

```text
[0/2] Re-checking globbed directories...
-- GLOB mismatch!
The following files were added:
  +.../src/two.cpp
[1/2] Re-running CMake...
-- 通配符找到 3 个源文件
```

构建工具先复查了一遍目录，发现名单变了，于是自动重新配置，新文件被编译进程序，输出变成 `源文件数=3 one()=1`。这是 `CONFIGURE_DEPENDS` 这个词的作用。

**再做一次对照。** 删掉新文件，打开 `"$lab/CMakeLists.txt"`，把 `CONFIGURE_DEPENDS` 这个词删掉，然后重复同样的步骤。

```bash
rm "$lab/src/two.cpp"
cmake --build "$lab/out"
printf 'int two() {\n    return 2;\n}\n' > "$lab/src/two.cpp"
cmake --build "$lab/out" && "$lab/out/s07_glob"
```

最后一行显示 `ninja: no work to do.`，程序仍然打印 `源文件数=2`。新文件明明在磁盘上，却被忽略了。没有 `CONFIGURE_DEPENDS` 时，通配符只在配置时刻执行一次，之后新增或删除文件，构建工具并不知道，要手动重新配置才行。

两种写法各有代价。

| 写法 | 好处 | 代价 |
| --- | --- | --- |
| 逐个写出文件名 | 清单就是准确的名单，新增文件时一定会有人改清单，评审时看得见。 | 文件多了以后清单很长。 |
| 通配符加 `CONFIGURE_DEPENDS` | 新增文件不用改清单。 | 每次构建都要先复查一遍目录。误放进目录的文件也会被编进去。 |
| 通配符不加 `CONFIGURE_DEPENDS` | 同上。 | 新增文件以后必须记得手动重新配置，否则会出现上面的现象。 |

CMake 的官方文档对「用通配符收集源文件」持保留态度，执行 `cmake --help-command file` 可以在 `GLOB` 的说明里读到原文。这个实验没有并入课程总工程，原因就是代价那一栏：并入以后，总工程每次构建都要多一步复查。

> 📝 **工程经验**：两个真实工程在这件事上做了不同的选择。Hector 的库清单逐个写出文件名，例如 `src/core/CMakeLists.txt` 第 3 到 19 行，它只在代码检查脚本 `cmake/HectorTooling.cmake` 第 18 行用通配符来列出要检查的文件。Infinity 有上千个源文件，它的 `src/CMakeLists.txt` 第 5 到 34 行连续五组 `file(GLOB_RECURSE ... CONFIGURE_DEPENDS ...)`，源文件名单完全靠通配符得到。第 22 行的 `list(FILTER infinity_cpp EXCLUDE REGEX .*_impl.cpp)` 再从找到的文件里去掉实现文件，因为实现文件由第 24 到 28 行的另一组通配符单独收集。

## 什么时候会走进 if？

```cmake
if(LEARN_MODULES)
    add_subdirectory(03-module)
endif()
```

这是[第七章的真实条件](../CMakeLists.txt)。`if` 能直接查这个变量的值。`ON` 会进入，`OFF`、空值和 0 会跳过。需要分几条路时，中间依次放 `elseif(另一个条件)` 和 `else()`。末尾用 `endif()` 收住整段。

| 我想问的问题 | 条件该怎么写？ |
| --- | --- |
| 变量设置过吗？哪怕它的值是 OFF。 | `if(DEFINED LEARN_MODULES)` |
| 这个目标已经建好了吗？ | `if(TARGET s07_math)` |
| 路径确实存在吗？ | `if(EXISTS "${dir}/settings.h.in")` |
| 两段文字相同吗？ | `if("${mode}" STREQUAL "Debug")` |
| 行数至少有两行吗？ | `if(rows GREATER_EQUAL 2)`。比较数字相等用 `EQUAL`。 |
| 处理器名是两种拼写中的一种吗？ | `if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64\|aarch64)$")`。竖线表示任选其一。 |
| 打开了开关，而且还没建过这个目标吗？ | `if(LEARN_MODULES AND NOT TARGET s07_geometry)`。满足其一用 `OR`。 |

更多细节见 [CMake 语言手册](https://cmake.org/cmake/help/latest/manual/cmake-language.7.html)。接着看[一个库怎样把头文件交给调用方](targets.md)，或[返回分类](README.md)。
