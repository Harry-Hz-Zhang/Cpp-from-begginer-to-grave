# 三、从文件夹找到真正的编译命令

先打开 [02-library 的清单](../02-library/CMakeLists.txt)。这里有三个名字。`s07_math` 提供计算，`s07_app` 打印答案，`s07_check` 验证答案。要找「谁用了谁」，从两个 `target_link_libraries` 读起。

## 目录只决定去哪里读清单

```cmake
add_subdirectory(07-build)
```

这行在根目录。它让 CMake 当场进入 `07-build`，读完[那份清单](../CMakeLists.txt)再回来读下一行。里面再调用 `add_subdirectory(02-library)`。因此库清单里的 `src/distance.cpp` 从 `02-library` 算起。

常用写法是 `add_subdirectory(源目录 [构建子目录] [EXCLUDE_FROM_ALL])`。方括号表示可选。工程内普通相对目录省略第二项时，构建目录里通常会重复这一层路径。第 11 章从工程外引入源码，要给它明确指定构建子目录，见[依赖练习](packages.md)。

| 在 `02-library` 读到这个变量 | 假设从总目录配置到 `build/study`，它指向哪里？ |
| --- | --- |
| `CMAKE_SOURCE_DIR` | 指向最外面的课程目录。 |
| `CMAKE_CURRENT_SOURCE_DIR` | 指向正在处理的 `07-build/02-library` 源目录。 |
| `CMAKE_BINARY_DIR` | 指向最外面的 `build/study`。 |
| `CMAKE_CURRENT_BINARY_DIR` | 指向 `build/study/07-build/02-library`。 |
| `PROJECT_SOURCE_DIR` 和 `PROJECT_BINARY_DIR` | 指向当前 `project` 对应的两处目录。例如进入 [04-options](../04-options/CMakeLists.txt) 后它声明了自己的工程，这两个值就跟着变了。 |
| `CMAKE_CURRENT_LIST_DIR` | 指向当前正在处理的清单或脚本所在目录。例如通过 `include` 进入另一个目录的脚本时，它可以用来找脚本旁边的文件。 |

## 同一个计算给两个程序用

```cmake
add_library(s07_math STATIC src/distance.cpp)
target_include_directories(s07_math PUBLIC include)
target_compile_features(s07_math PUBLIC cxx_std_20)

add_executable(s07_app app/main.cpp)
target_link_libraries(s07_app PRIVATE s07_math)
```

1. `add_library(库名 类型 源文件...)` 登记一个库。这里选了 `STATIC`，所以构建时会把[实现](../02-library/src/distance.cpp)编译成目标文件，再把目标文件归档。这台 Mac 上产物叫 `libs07_math.a`。库里不需要 `main`。
2. `target_include_directories(目标 可见范围 路径...)` 告诉编译器到哪里找头文件。给出 `include` 后，再拼上代码里的 `lesson/distance.h`，就找到了[这份声明](../02-library/include/lesson/distance.h)。如果误写 `include/lesson`，就多拼了一次 `lesson`。
3. `target_compile_features(目标 可见范围 特性...)` 说使用这个库至少要有 C++20 的语言能力。更高的标准也能满足这个要求。
4. `add_executable(程序名 源文件...)` 创建一个可执行目标。这里的[入口](../02-library/app/main.cpp)负责传入 2 和 7。多个源文件用空格分开，例如 `add_executable(s07_pair main.cpp square.cpp)`。
5. `target_link_libraries(使用者 可见范围 依赖...)` 里第一个参数是使用者。构建应用时，CMake 知道先准备好需要的库，还会把库公开的编译要求交给应用。测试程序也用这条命令连接同一份库。

## 每个 PUBLIC 到底是给谁看的？

看第二行时，用两个人代替术语。甲正在编译库自己的 `distance.cpp`，乙正在编译应用的 `main.cpp`。他们都写了相同的 `#include`。谁能拿到 `include` 这条搜索路径？

| 这条路径怎么写？ | 甲能拿到吗？ | 乙能拿到吗？ | 在本例发生什么？ |
| --- | --- | --- | --- |
| `PRIVATE include` | 能。 | 不能。 | 库能编，应用编不过。 |
| `PUBLIC include` | 能。 | 能。 | 两边都找得到头文件。 |
| `INTERFACE include` | 不能。 | 能。 | 库自己的实现先缺了一条路径。 |

最后一条命令写的是 `target_link_libraries(s07_app PRIVATE s07_math)`，为什么乙还能拿到头文件？因为这一行里的使用者正是乙。`PRIVATE` 管的是乙还会不会把要求继续交给下一位。静态库内部依赖的其他库仍可能要参加最终链接，这张表只讨论编译时的头文件路径。

**亲眼找那条路径。** 在根目录用新的构建目录运行下列命令。先找到编译 `app/main.cpp` 那一行。`-I` 后面会带着以 `02-library/include` 结尾的路径。再找最后的链接命令，里面有 `libs07_math.a`。

```bash
cmake -S . -B build/paths -G Ninja
cmake --build build/paths --target s07_app --verbose
```

只把 `target_include_directories` 那行的 `PUBLIC` 改成 `PRIVATE`，再跑第二条。Ninja 会先重新生成规则。对照新命令，应用少了那一项 `-I`。在本机用副本复现时，第一条关键报错是 `fatal error: 'lesson/distance.h' file not found`。改回 `PUBLIC` 再构建。这里缺的是声明的搜索路径。遇到 `Undefined symbols` 则回头检查定义有没有参与链接。

## 把链条加长到三个目标

上面的例子只有库和应用两层，「下一位」并不存在。真实工程里经常是三层：应用用了甲库，甲库又用了乙库。这时要回答的问题是：**应用只链接了甲库，它能不能直接包含乙库的头文件？** 答案取决于甲库链接乙库时写的那一个词。

打开 [06-visibility](../06-visibility) 目录。三个目标排成一条链：应用 `s07_chain` 使用几何库 `s07_area`，几何库使用单位库 `s07_unit`。[清单](../06-visibility/CMakeLists.txt)的主体如下。

```cmake
set(S07_VIS PRIVATE CACHE STRING "s07_area links s07_unit with PRIVATE, PUBLIC or INTERFACE")

add_library(s07_unit STATIC unit/scale.cpp)
target_include_directories(s07_unit PUBLIC unit/include)

add_library(s07_area STATIC geometry/area.cpp)
target_include_directories(s07_area PUBLIC geometry/include)
target_link_libraries(s07_area ${S07_VIS} s07_unit)

add_executable(s07_chain app/main.cpp)
target_link_libraries(s07_chain PRIVATE s07_area)
```

整个实验只换 `S07_VIS` 这一个词，它出现在 `target_link_libraries(s07_area ...)` 那一行。单位库只有一个函数 `scale()`，返回 10。

怎样知道一个源文件找不找得到某个头文件？[几何库的实现](../06-visibility/geometry/area.cpp)和[应用的入口](../06-visibility/app/main.cpp)都用了预处理指令 `__has_include`。它在预处理时回答「这条 `#include` 现在找得到文件吗」，所以程序自己就能把结果打印出来，不用我们去读报错。

```cpp
#if __has_include("unit/scale.h")
#include "unit/scale.h"
int area(int width, int height) { return width * height * scale(); }
bool geometry_sees_unit() { return true; }
#else
int area(int width, int height) { return width * height; }
bool geometry_sees_unit() { return false; }
#endif
```

几何库找得到头文件时，面积会乘以 10；找不到时走另一条分支，不乘。

**先猜下表的每一格，再运行。** 三个关键字各用一个构建目录。

```bash
cmake -S 07-build/06-visibility -B build/vis-private -G Ninja -DS07_VIS=PRIVATE
cmake --build build/vis-private --verbose && ./build/vis-private/s07_chain
cmake -S 07-build/06-visibility -B build/vis-public -G Ninja -DS07_VIS=PUBLIC
cmake --build build/vis-public --verbose && ./build/vis-public/s07_chain
cmake -S 07-build/06-visibility -B build/vis-interface -G Ninja -DS07_VIS=INTERFACE
cmake --build build/vis-interface --verbose && ./build/vis-interface/s07_chain
```

| 几何库链接单位库时写的词 | 编译几何库时找得到 `unit/scale.h` 吗 | 编译应用时找得到吗 | `area(2, 3)` 的结果 | 链接应用的命令里有 `libs07_unit.a` 吗 |
| --- | --- | --- | --- | --- |
| `PRIVATE` | 是 | 否 | 60 | 有 |
| `PUBLIC` | 是 | 是 | 60 | 有 |
| `INTERFACE` | 否 | 是 | 6 | 有 |

**先看前两列。** `PRIVATE` 的意思是「我自己编译时要用，但是不转交给使用我的人」。`PUBLIC` 的意思是「我自己要用，使用我的人也要用」。`INTERFACE` 的意思是「我自己不用，只转交给使用我的人」。第三行里几何库自己找不到头文件，只好走了不乘 10 的那条分支，所以结果变成 6。

**再看最后一列。** 在 `--verbose` 输出的最后一条命令里找 `-o s07_chain`，三种写法下它的后面都跟着 `libs07_area.a libs07_unit.a`。静态库只是一包目标文件，它自己不做链接，它用到的函数实现必须跟着它一起交给最终的程序。也就是说，关键字决定的是「头文件路径和编译选项传不传」，静态库的实现文件无论如何都会被带到最后一步。

**怎样为自己的库选词？** 只问一个问题：我的公共头文件里有没有包含对方的头文件？

- 有。使用我的人编译时也必须找得到它，写 `PUBLIC`。
- 没有，只有我的 `.cpp` 文件用到对方。写 `PRIVATE`。
- 我自己不编译任何源文件，只是替别人捎带要求。写 `INTERFACE`。

拿不准时先写 `PRIVATE`。它传出去的东西最少，写错了编译器会立刻用「找不到头文件」提醒你，再改成 `PUBLIC` 就行。

> 📝 **工程经验**：依赖能不公开就不公开。一个库把依赖写成 `PUBLIC`，等于让所有使用者都间接依赖了那个库，以后想换掉它就要牵动所有人。Hector 的 `src/core/CMakeLists.txt` 第 20 到 21 行同时用了两个词：`hector_index` 写在 `PUBLIC` 后面，因为核心库的接口文件 `table.cppm` 第 20 行就写着 `import hector.index;`，使用核心库的人也必须能找到索引模块；`hector_distance` 写在 `PRIVATE` 后面，因为只有实现文件 `table_impl.cpp` 第 28 行导入了它。再看 `src/server/CMakeLists.txt` 第 10 行，`hectord` 只链接了 `hector_server`，却能使用核心库的类型，原因正是第 5 行把 `hector_core` 写成了 `PUBLIC`。

## CMake 到底记下了什么：目标的属性

`target_include_directories`、`target_link_libraries` 这些命令并不神秘，它们做的事情只是往目标身上的几个**属性**里写值。属性就是挂在目标上的、有名字的一项记录。`get_target_property(变量 目标 属性名)` 可以把它读出来。

单独配置 `06-visibility` 时，清单末尾的这几行会打印四个属性。

```cmake
foreach(prop INCLUDE_DIRECTORIES INTERFACE_INCLUDE_DIRECTORIES LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
    get_target_property(value s07_area ${prop})
    message(STATUS "s07_area 的 ${prop} = ${value}")
endforeach()
```

回头看刚才三次配置的输出，把两个链接属性抄成一张表。

| `S07_VIS` 的值 | `LINK_LIBRARIES` | `INTERFACE_LINK_LIBRARIES` |
| --- | --- | --- |
| `PRIVATE` | `s07_unit` | `$<LINK_ONLY:s07_unit>` |
| `PUBLIC` | `s07_unit` | `s07_unit` |
| `INTERFACE` | `value-NOTFOUND` | `s07_unit` |

规律只有一条：**不带 `INTERFACE_` 前缀的属性是「我自己用的」，带前缀的是「交给使用者的」。** `PRIVATE` 只写前一个，`INTERFACE` 只写后一个，`PUBLIC` 两个都写。三个关键字的全部含义就是这张表。

表里有两处特别的值。`value-NOTFOUND` 表示这个属性从来没有被设置过。`$<LINK_ONLY:s07_unit>` 是一个生成器表达式，意思是「最后链接时带上它，但是它的头文件路径不要传给使用者」，这正好对应上一节观察到的现象：`PRIVATE` 时应用找不到头文件，链接命令里却仍然有 `libs07_unit.a`。

> 📝 **工程经验**：属性可以被清单自己读出来做检查，这让「架构规则」能够自动执行。Hector 规定底层模块不能反过来依赖上层模块。它的 `cmake/HectorLayering.cmake` 第 22 行用 `get_target_property(_links ${_target} LINK_LIBRARIES)` 读出每个库直接链接了谁，发现不允许的依赖就在第 31 行用 `message(FATAL_ERROR ...)` 中止配置。这样一来，有人写错依赖方向时，连配置都通不过。

## 库不只有静态库一种

`add_library` 的第二个参数决定库的种类。[08-library-kinds 的清单](../08-library-kinds/CMakeLists.txt)把同一份 `greet.cpp` 做成了几种不同的库。静态库和动态库的对照已经在[符号与链接](symbols.md)一篇做过，这里看另外三种。先单独配置并构建这个目录。

```bash
cmake -S 07-build/08-library-kinds -B build/kinds -G Ninja
cmake --build build/kinds --clean-first --verbose
```

**对象库**只把源文件编译成目标文件，不做归档。

```cmake
add_library(s07_greet_objects OBJECT greet.cpp)
add_executable(s07_use_objects main.cpp)
target_link_libraries(s07_use_objects PRIVATE s07_greet_objects)
```

在构建输出里找 `-o s07_use_objects` 所在的链接命令。它的前面直接写着 `CMakeFiles/s07_greet_objects.dir/greet.cpp.o`，没有任何 `.a` 文件，构建目录里也找不到 `libs07_greet_objects.a`。对象库适合「同一批目标文件要交给好几个目标」的场合，它们只需要编译一次。

**接口库**自己不编译任何文件，只负责把要求交给使用者。

```cmake
add_library(s07_polite INTERFACE)
target_include_directories(s07_polite INTERFACE header)
add_executable(s07_use_header polite_main.cpp)
target_link_libraries(s07_use_header PRIVATE s07_polite)
```

[polite.h](../08-library-kinds/header/polite/polite.h) 把全部实现都写在头文件里，这种库叫只有头文件的库。接口库没有源文件，所以它的要求只能写成 `INTERFACE`。在构建输出里找编译 `polite_main.cpp` 的命令，能看到 `-I` 后面是以 `header` 结尾的路径，这条路径就是接口库交过来的。运行 `./build/kinds/s07_use_header` 会打印 `hello, reader`。

**导入目标**不是本工程编出来的。它只是一个名字，背后是一组指向工程外部文件的属性。`find_package` 找到一个包以后，交给你的通常就是导入目标。清单用下面两行来验证。

```cmake
find_package(Threads REQUIRED)
get_target_property(threads_imported Threads::Threads IMPORTED)
```

配置这个目录时，输出里有下面两行。属性 `IMPORTED` 为真，说明 `Threads::Threads` 是导入目标，而我们自己用 `add_library` 创建的库不是。

```text
-- Threads::Threads 是导入目标吗：TRUE
-- s07_greet_static 是导入目标吗：FALSE
```

导入目标的名字习惯带两个冒号，例如 `GTest::gtest_main`、`absl::statusor`。这个习惯有实际的好处，下一小节会看到。

另外还有一种写法 `add_library(Lesson::Math ALIAS s07_math)`，它只是给已有的目标再起一个名字，叫别名目标。

还有两个小知识。`add_library(名字 源文件...)` 省略种类时，CMake 按变量 `BUILD_SHARED_LIBS` 决定做成动态库还是静态库，这个变量没有设置时得到静态库，Infinity 的 `src/CMakeLists.txt` 第 238 行就省略了种类。`target_sources(目标 PRIVATE 文件...)` 可以在目标创建以后再追加源文件，[模块的构建](modules.md)一篇用它来登记模块文件。

### target_link_libraries 里可以写四种东西

读 Infinity 的 `src/CMakeLists.txt` 第 330 行开始的链接列表时，你会发现里面的写法五花八门。它们可以归成四类。

| 写法的样子 | Infinity 里的例子 | CMake 怎样处理 |
| --- | --- | --- |
| 本工程的目标名 | `infinity_core`、`sql_parser` | 链接这个目标的产物，并接收它公开的要求。 |
| 带两个冒号的导入目标 | `Boost::asio`、`RocksDB::rocksdb` | 同上，只是这个目标来自 `find_package`。 |
| 库文件的名字或路径 | `miniocpp.a`、`${JEMALLOC_STATIC_LIB}` | 原样交给链接器，不附带任何头文件路径。 |
| 一个不带后缀的普通单词 | `dl` | 如果没有同名目标，就当作系统库，变成链接参数 `-ldl`。 |

第四类藏着一个陷阱：名字拼错了，CMake 不会报错。它找不到同名目标，就把这个词当成库名交给链接器，要等到链接才失败。带两个冒号的名字不会这样，CMake 知道这种名字只可能是目标。下面在临时目录里对比两种拼错。

```bash
lab="$(mktemp -d)" && printf 'int main() {}\n' > "$lab/a.cpp"
printf '%s\n' 'cmake_minimum_required(VERSION 3.28)' 'project(T LANGUAGES CXX)' \
  'add_executable(a a.cpp)' 'target_link_libraries(a PRIVATE s07_mth)' > "$lab/CMakeLists.txt"
cmake -S "$lab" -B "$lab/out" -G Ninja && cmake --build "$lab/out"
```

配置顺利通过，构建到链接时才报 `ld: library 's07_mth' not found`。把清单里的 `s07_mth` 换成带两个冒号的 `Lesson::Mth`，再执行最后一行。这次配置阶段就停下了。

```text
CMake Error at CMakeLists.txt:4 (target_link_libraries):
  Target "a" links to:

    Lesson::Mth

  but the target was not found.
```

> 📝 **工程经验**：给库起一个带两个冒号的别名，并且总是链接这个别名，可以让拼写错误在配置阶段就暴露，不用等到几分钟以后的链接。这也是第三方库普遍提供 `名字::名字` 形式目标的原因。Hector 链接第三方库时全部使用这种名字，例如 `src/core/CMakeLists.txt` 第 20 到 21 行的 `absl::flat_hash_map` 和 `spdlog::spdlog`。

## 对整个目录生效的老写法

到这里为止，课程用的都是以 `target_` 开头的命令，每一条都点名了要影响哪个目标。读 Infinity 的清单时会遇到另一类命令，它们不点名，而是对「整个目录」生效。

| 目标级命令 | 对应的目录级命令 |
| --- | --- |
| `target_include_directories(目标 ...)` | `include_directories(...)` |
| `target_compile_options(目标 ...)` | `add_compile_options(...)` |
| `target_compile_definitions(目标 ...)` | `add_definitions(...)` 或 `add_compile_definitions(...)` |
| `target_link_options(目标 ...)` | `add_link_options(...)` |

此外还有一个全局变量 `CMAKE_CXX_FLAGS`。它是一段普通文字，里面的内容会被加进本目录每一条 C++ 编译命令。

「整个目录」到底包括谁？打开 [10-directory 的清单](../10-directory/CMakeLists.txt)。同一个 [who.cpp](../10-directory/who.cpp) 被编成两个程序，三种写法都夹在它们中间。

```cmake
add_executable(s07_dir_before who.cpp)

add_compile_options(-DFROM_OPTIONS)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DFROM_FLAGS")

add_executable(s07_dir_after who.cpp)
target_compile_definitions(s07_dir_after PRIVATE FROM_TARGET)
```

`who.cpp` 会报告编译自己时命令行上带了哪几个宏。**先猜两个程序各自的输出，再运行。**

```bash
cmake -S 07-build/10-directory -B build/directory -G Ninja
cmake --build build/directory
./build/directory/s07_dir_before
./build/directory/s07_dir_after
```

```text
add_compile_options=无 CMAKE_CXX_FLAGS=有 target=无
add_compile_options=有 CMAKE_CXX_FLAGS=有 target=有
```

三种写法的作用范围各不相同。

- `add_compile_options` 只影响**写在它后面**创建的目标，所以前一个程序没有得到 `FROM_OPTIONS`。
- `CMAKE_CXX_FLAGS` 对两个程序都生效，哪怕前一个程序创建时它还没有被修改。CMake 要等这个目录的清单全部读完，才去读取这个变量的最终值。
- `target_compile_definitions` 只影响被点名的那一个目标，写在哪里都一样。

追加 `CMAKE_CXX_FLAGS` 时必须把原来的值一起写上，也就是 `"${CMAKE_CXX_FLAGS} 新参数"`。如果只写 `set(CMAKE_CXX_FLAGS "-DFROM_FLAGS")`，前面已经加进去的参数就全丢了。

目录级命令彼此之间也不完全一致。我们另外验证过，把 `include_directories` 写在两个目标之间，它会同时影响前后两个目标，这一点和 `add_compile_options` 不同。

> 📝 **工程经验**：现代的写法偏向目标级命令，原因是目录级命令的效果取决于「写在第几行」和「目标在哪个目录」，工程一大就很难看出某个参数到底影响了谁，第三方库的源码也可能被一起影响。Hector 全部使用目标级命令，它在 `CMakeLists.txt` 第 24 到 35 行写了一个函数 `hector_target_defaults`，每个目标创建以后调用一次，其中第 30 和 32 行用 `target_compile_options` 加参数。Infinity 用的是老写法：`CMakeLists.txt` 第 66 行往 `CMAKE_CXX_FLAGS` 里追加警告参数，第 64 行用 `add_link_options` 指定链接器，第 140 行用 `include_directories` 加入 vcpkg 的头文件目录，`benchmark/CMakeLists.txt` 第 1 到 6 行连用三次 `include_directories` 和一次 `add_definitions`。两种写法都能工作，读 Infinity 时记住上面的三条范围规则就够了。

对照 [CMake 构建模型](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html)可以查到更完整的传递规则。继续做[开关和头文件实验](options.md)，或[返回分类](README.md)。
