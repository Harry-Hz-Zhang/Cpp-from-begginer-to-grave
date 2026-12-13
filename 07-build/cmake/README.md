# CMake 从哪一行读起？

假设你写好了 [three.cpp](../../01-clion/three.cpp)。你知道它只负责打印 3。电脑还需要知道，要编译哪个文件，程序叫什么，生成后去哪里找。先把这三件事说清楚，就能跑第一个工程了。

## 先看一份只有三行的清单

假设一个空文件夹里只放一份 `three.cpp` 和一份 `CMakeLists.txt`。清单的完整内容可以这样写。现成的总工程已有这些设置，不用把这段再粘到根目录。

```cmake
cmake_minimum_required(VERSION 4.4)
project(First LANGUAGES CXX)
add_executable(three three.cpp)
```

第一行说读取清单的 CMake 至少需要 4.4。这里沿用课程的版本要求，这个数字该怎样选，[清单的语法](language.md)一篇会讲。**CMake 自己不编译代码。** 它读完清单以后，只负责写出一份给构建工具看的规则，真正调用编译器的是构建工具 Ninja。第二行把工程叫作 `First`，请 CMake 找到能编译 C++ 的编译器并检查它能否工作。第三行请它登记一个名为 `three` 的可执行目标，用后面那个源文件来做。

**工程可以装下很多目标。** 办公桌上同时放着一份清单和几十份源文件，读清单的人才知道哪些文件要编到一起。把工程名改成 `Second`，你仍然会得到 `three`。把第三行第一个参数改成 `sum`，才会得到叫 `sum` 的程序。

要亲自运行这三行，可以在工程根目录打开终端，执行下面这一组命令。它在临时目录里搭一个小工程，最后一行会打印 3。

```bash
lab=$(mktemp -d)
cp 01-clion/three.cpp "$lab/"
printf '%s\n' 'cmake_minimum_required(VERSION 4.4)' 'project(First LANGUAGES CXX)' 'add_executable(three three.cpp)' > "$lab/CMakeLists.txt"
cmake -S "$lab" -B "$lab/out" -G Ninja
cmake --build "$lab/out"
"$lab/out/three"
```

前三行由终端执行。`mktemp -d` 新建一个空目录，`lab` 记下路径。`cp` 复制源文件。`printf` 每次写一行，`>` 把这些行存进新清单。后面两行分别让 CMake 准备规则、让构建工具照着规则生成程序。最后一行才真正启动它。

## 对着 CLion 认出这四件事

| 你在做什么？ | 谁在工作？ | 做完后能看到什么？ |
| --- | --- | --- |
| 重新加载 CMake 项目。 | 配置时 CMake 读清单、找工具并登记目标。生成时它把这些决定写成具体的构建规则。这两个时刻的区别见[四个时刻](phases.md)。 | 选 Ninja 时构建目录里有 `CMakeCache.txt` 和 `build.ninja`，此时可能还没有程序。 |
| 构建 `three`。 | Ninja 判断哪些输入变了，调用编译器生成目标文件，再通过编译器驱动调用链接器。 | 出现可执行文件 `three`。一个程序可以由多个 `.o` 目标文件链接而成。 |
| 运行 `three`。 | 操作系统启动刚才的可执行文件，程序进入 `main`。CLion 通常会先构建。 | 控制台显示 3。 |
| 从总工程运行同名测试。 | CTest 按登记的命令启动程序，并按测试规则判断结果。 | 测试窗口显示通过或失败。上面的三行小工程还没登记测试。 |

## 按问题查命令

分类讲义一共十三篇。前五篇是主线，第一遍学习按顺序读。后面几篇各解决一类问题，可以等遇到问题时再查。

| 我现在想知道什么？ | 到哪一篇查？ |
| --- | --- |
| 终端里几个短横线是什么意思？为什么换了编译器还显示旧的？ | [一、配置、构建、运行和预设](terminal.md) |
| 括号里怎样分隔参数？引号去掉有区别吗？源文件能不能不逐个写？ | [二、清单的语法](language.md) |
| 一个库为什么能给两个程序用？`PUBLIC` 和 `PRIVATE` 怎么选？ | [三、目录、库和目标](targets.md) |
| 什么时候写出头文件？为什么目标名跟程序名不同？ | [四、动手改变编译结果](options.md) |
| 怎么只检查一个程序？`ctest` 为什么说没有测试？ | [五、测试和输出](tests.md) |
| 怎么引入第三方库？找不到包怎么排查？ | [六、包和生成代码](packages.md) |
| 真项目里的几十行脚本该从哪儿看？ | [七、对照 Hector 和 Infinity](projects.md)，第一遍可以跳过。 |
| `Undefined symbols` 和 `duplicate symbol` 是什么意思？静态库和动态库差在哪？ | [八、符号与链接](symbols.md) |
| 清单里的命令到底什么时候执行？尖括号为什么打印不出来？ | [九、一份清单里的四个时刻](phases.md) |
| `import` 的模块是怎么编出来的？为什么要换编译器？ | [十、C++20 模块的构建](modules.md) |
| Debug 和 Release 差在哪？怎样让越界访问当场报错？ | [十一、构建类型、检查器和预设](configs.md) |
| Infinity 的库是从哪里来的？工具链文件是什么？ | [十二、工具链文件和 vcpkg](toolchain.md)，第一遍可以跳过。 |
| 某个命令行参数叫什么来着？ | [十三、命令行速查表](cheatsheet.md) |

想把学到的东西串起来，就做一遍[从空目录搭一个多目录工程](../05-from-scratch/README.md)。

遇到没见过的参数，先在终端输入 `cmake --help-command add_library`。把最后一个词换成想查的命令即可。变量用 `cmake --help-variable CMAKE_CXX_STANDARD`，属性用 `cmake --help-property OUTPUT_NAME`。第三方包自己提供的命令要到对应包里查。

[回到第 7 章的 C++ 文件拆分练习](../README.md) · [回到课程目录](../../README.md)
