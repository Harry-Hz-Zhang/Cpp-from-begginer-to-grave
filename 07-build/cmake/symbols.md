# 八、打开目标文件，看链接器到底在找什么

第 7 章第 1 节里，你故意只把 `main.o` 交给链接器，得到了一段 `Undefined symbols` 的报错。这一篇接着往下走，回答三个问题。链接器说的「符号」是什么？为什么函数体不能随便写进头文件？静态库和动态库的差别在哪里？

这一篇的实验会让你临时改动两个文件。每次改完都请按提示改回原样，后面不再重复提醒。

## 目标文件里记着两类名字

先在课程根目录重新得到两个目标文件。这几条命令和第 1 节用的一样，变量 `out` 记住临时目录的位置，后面的命令要在同一个终端里执行。

```bash
out="$(mktemp -d)"
clang++ -std=c++20 -c 07-build/01-pair/main.cpp -o "$out/main.o"
clang++ -std=c++20 -c 07-build/01-pair/square.cpp -o "$out/square.o"
```

一个目标文件里记着两类名字。一类是「我这里有」，另一类是「我需要，但我这里没有」。这些名字叫作**符号**。工具 `nm` 可以把它们列出来，参数 `-C` 让它把名字还原成我们写代码时的样子。

```bash
nm -C "$out/square.o" | grep square
nm -C "$out/main.o" | grep square
```

```text
0000000000000000 T square(int)
                 U square(int)
```

第一行来自 `square.o`。字母 `T` 表示这份文件里有这个函数的机器指令，左边的数字是它在文件里的位置。第二行来自 `main.o`。字母 `U` 是 undefined 的缩写，表示这里只发出了调用，实现要到别处找，所以左边没有位置。

**链接器的第一件工作，就是给每个 `U` 找到一个同名的 `T`。** 这件事叫符号解析。第 1 节里只把 `main.o` 交给它，`square(int)` 这个 `U` 找不到对应的 `T`，于是报了 `Undefined symbols`。报错里写的名字和 `nm` 里看到的是同一个。全部名字都对上以后，链接器还要做第二件工作：把各个目标文件拼成一个程序，并把每一处调用改成被调用函数的最终位置。

## 名字里为什么多出一个字母 i

去掉 `-C` 再看一次。

```bash
nm "$out/square.o" | grep square
```

```text
0000000000000000 T __Z6squarei
```

这才是目标文件里真实存放的名字。`6` 是 `square` 的字母个数，末尾的 `i` 代表参数类型 `int`。编译器把参数类型编进名字里，这种做法叫**名字修饰**。C++ 允许两个函数同名而参数不同，靠的就是修饰以后的名字不同。

名字修饰还能解释一种常见事故。头文件里声明的是 `int square(int)`，源文件里却不小心定义成了参数为 `long` 的版本。下面在临时目录里造一个这样的源文件，看看会发生什么。

```bash
printf '#include "square.h"\nint square(long x) { return static_cast<int>(x * x); }\n' > "$out/square_long.cpp"
clang++ -std=c++20 -I07-build/01-pair -c "$out/square_long.cpp" -o "$out/square_long.o"
nm "$out/square_long.o" | grep square
clang++ "$out/main.o" "$out/square_long.o" -o "$out/pair"
```

第二条命令编译成功，没有任何警告，因为在编译器看来这只是又定义了一个同名而参数不同的函数。第三条命令显示它提供的名字是 `__Z6squarel`，末尾是代表 `long` 的字母 `l`。第四条命令链接失败，报错和第 1 节一模一样。

```text
Undefined symbols for architecture arm64:
  "square(int)", referenced from:
      _main in main.o
```

`main.o` 要找的是 `__Z6squarei`，交上来的却是 `__Z6squarel`，名字差一个字母就对不上。所以看到 `Undefined symbols` 时有两种可能：一种是实现所在的文件根本没有参加链接，另一种是实现参加了链接，但是参数类型和声明不一致。

> 📝 **工程经验**：声明和定义不一致时，编译器不报错，要等到链接才暴露，而且报错只说「找不到」，不说「类型写错了」。真实工程里让定义所在的源文件也包含自己的头文件，是为了尽早发现一部分不一致，例如返回类型不同就会在编译时报错。Hector 的 `src/server/proto_convert.cpp` 开头就包含了自己的 `proto_convert.h`，课程的 `square.cpp` 第一行包含 `square.h` 也是同样的习惯。

## 同一个名字出现两个 T 会怎样

反过来，如果两个目标文件都说「`twice` 我这里有」，链接器该用哪一个？打开 [07-symbols](../07-symbols) 目录。[twice.h](../07-symbols/twice.h) 把函数体直接写在了头文件里，[helper.cpp](../07-symbols/helper.cpp) 和 [main.cpp](../07-symbols/main.cpp) 都包含了它。

```cpp
// twice.h
#pragma once

inline int twice(int x) {
    return x * 2;
}
```

先确认现在的样子能正常工作。这个目录自带 `project`，可以单独配置。

```bash
cmake -S 07-build/07-symbols -B build/symbols -G Ninja
cmake --build build/symbols
./build/symbols/s07_twice
```

程序打印 6。`twice(2)` 得到 4，`helper()` 里的 `twice(1)` 得到 2，相加是 6。

**现在把 `twice.h` 里的 `inline` 这个词删掉，保存，再执行第二条命令。** 两个源文件都能通过编译，最后一步链接失败。本机的报错如下，路径做了缩短。

```text
duplicate symbol 'twice(int)' in:
    .../CMakeFiles/s07_twice.dir/helper.cpp.o
    .../CMakeFiles/s07_twice.dir/main.cpp.o
ld: 1 duplicate symbols
```

`#include` 做的事情只是把头文件的文字原样贴进来。两个源文件各贴了一份函数体，各自编出一个 `T twice(int)`，链接器不知道该用哪一个。`#pragma once` 帮不上忙，它只保证同一个源文件里不重复贴，管不了两个源文件。

C++ 有一条规则：**一个普通函数在整个程序里只能有一份定义。** 这条规则叫单一定义规则，英文缩写是 ODR。违反它的修法有两种。

第一种修法是头文件里只留声明 `int twice(int x);`，把函数体搬进某一个 `.cpp` 文件。这正是 `square.h` 和 `square.cpp` 的分工，也是最常用的做法。

第二种修法是把 `inline` 加回去。**现在请把它加回去并重新构建**，程序又能打印 6 了。`inline` 的意思是「各个源文件里的这份定义是同一个东西，链接器留一份就行」。用 `nm -m` 可以看到这个标记。

```bash
nm -m build/symbols/CMakeFiles/s07_twice.dir/main.cpp.o | grep twice
```

```text
0000000000000080 (__TEXT,__text) weak external __Z5twicei
```

关键是 `weak` 这个词。带着它的定义允许重复，链接器会从几份里挑一份留下。删掉 `inline` 时，这一行没有 `weak`，两份定义就成了冲突。

**哪些东西可以把定义放进头文件？** 带 `inline` 的函数可以，写在类定义里面的成员函数可以，模板也可以，它们都被允许在多个源文件里各出现一份。普通函数和普通的全局变量不可以。第 6 章的模板把定义写在头文件里，就是因为模板属于被允许的那一类。

## 链接成功了，程序却在运行时崩溃

两个目标文件能链接在一起并且正确运行，需要它们对很多细节有一致的约定：名字怎样修饰，参数怎样传递，一个类型在内存里占多少字节，每个成员排在第几个位置。这一整套约定叫**应用二进制接口**，英文缩写是 ABI。

名字修饰只是 ABI 的一部分。链接器只核对名字，不核对内存布局。如果同一个头文件被两个源文件用不同的编译选项编译，两边对同一个类型的布局就可能不一样。这时名字完全对得上，链接顺利通过，程序却会在运行时读到错位的数据。

> 📝 **工程经验**：混用「自己编译的代码」和「别人编译好的库」时，最容易踩到 ABI 不一致。Hector 的 `cmake/HectorSanitizers.cmake` 第 23 到 28 行的注释记录了一次这样的事故：打开地址检查器以后，Abseil 的头文件会改变哈希表的内存布局，而 Homebrew 提供的 Abseil 库是按普通布局编译好的，两边不一致，程序在第一次插入数据时崩溃。Hector 的修法是给自己的每一个目标都加上同一个宏 `NDEBUG_SANITIZER`，让所有源文件看到的布局保持一致。注释里写的「ODR 违规」指的就是同一个 `inline` 函数在不同源文件里实际上成了两种样子。

现在只需要记住结论：同一个程序里的全部源文件，以及它链接的库，应该用互相兼容的编译器和编译选项来构建。

## 静态库和动态库的最小对照

打开 [08-library-kinds 的清单](../08-library-kinds/CMakeLists.txt)，先看前两段。同一份 [greet.cpp](../08-library-kinds/greet.cpp) 被做成了两种库，两个程序用的是同一个 [main.cpp](../08-library-kinds/main.cpp)。

```cmake
add_library(s07_greet_static STATIC greet.cpp)
add_executable(s07_use_static main.cpp)
target_link_libraries(s07_use_static PRIVATE s07_greet_static)

add_library(s07_greet_shared SHARED greet.cpp)
add_executable(s07_use_shared main.cpp)
target_link_libraries(s07_use_shared PRIVATE s07_greet_shared)
```

两段清单只差一个词。`STATIC` 生成静态库，`SHARED` 生成动态库。单独配置并构建这个目录。

```bash
cmake -S 07-build/08-library-kinds -B build/kinds -G Ninja
cmake --build build/kinds
./build/kinds/s07_use_static
./build/kinds/s07_use_shared
```

两个程序都打印 `hello`，从输出看不出差别。差别要用下面三组命令来看。

**第一组，看库文件本身是什么。**

```bash
ar -t build/kinds/libs07_greet_static.a
file build/kinds/libs07_greet_shared.dylib
```

```text
__.SYMDEF SORTED
greet.cpp.o
build/kinds/libs07_greet_shared.dylib: Mach-O 64-bit dynamically linked shared library arm64
```

`ar -t` 列出静态库里装着的文件。静态库只是一个归档，里面是目标文件 `greet.cpp.o`，再加一份方便链接器查找的符号目录 `__.SYMDEF SORTED`。动态库则是一个已经链接好的文件，系统可以直接把它加载进内存。

**第二组，看 `greet` 这个函数最后在哪里。**

```bash
nm -C build/kinds/s07_use_static | grep greet
nm -C build/kinds/s07_use_shared | grep greet
```

```text
00000001000016f4 T greet()
                 U greet()
```

左边的数字是函数在程序里的位置，你的电脑上可能是另一个数。用静态库的程序里有一个 `T greet()`，说明链接时函数的机器指令已经被复制进了程序。用动态库的程序里仍然是 `U greet()`，实现留在了 `.dylib` 里，要等程序启动时再去找。

**第三组，看程序运行时还依赖哪些文件。**

```bash
otool -L build/kinds/s07_use_static
otool -L build/kinds/s07_use_shared
```

`otool -L` 列出一个程序启动时要加载的动态库。两份输出都有系统自带的 `libc++` 和 `libSystem`。第二份多了一行 `@rpath/libs07_greet_shared.dylib`。`@rpath` 表示「到程序里记录的搜索目录中去找」，CMake 在链接时把构建目录记了进去，所以程序在构建目录里能直接运行。

**改一处，先猜再运行。** 把动态库暂时改个名字，再分别运行两个程序。先猜哪一个还能运行。

```bash
mv build/kinds/libs07_greet_shared.dylib build/kinds/hidden.dylib
./build/kinds/s07_use_static
./build/kinds/s07_use_shared
mv build/kinds/hidden.dylib build/kinds/libs07_greet_shared.dylib
```

用静态库的程序照常打印 `hello`。用动态库的程序还没有进入 `main` 就被系统终止，本机报错的第一行如下。这个报错来自系统的动态加载器 `dyld`，时间点在程序启动时，编译和链接阶段都不会出现它。

```text
dyld[20760]: Library not loaded: @rpath/libs07_greet_shared.dylib
```

两种库的取舍可以归纳成下面这张表。

| 比较的方面 | 静态库 | 动态库 |
| --- | --- | --- |
| macOS 上的文件后缀 | `.a` | `.dylib`，Linux 上是 `.so`。 |
| 函数的机器指令在哪里 | 链接时被复制进每一个使用它的程序。 | 留在库文件里，多个程序可以共用同一份。 |
| 运行时还需要库文件吗 | 不需要。 | 需要，而且系统要能找到它。 |
| 库更新以后 | 每个程序都要重新链接。 | 替换库文件就行，前提是 ABI 没有变。 |

> 📝 **工程经验**：服务端程序经常选择静态链接，因为部署时只要复制一个可执行文件，不用担心目标机器上缺少某个动态库，或者动态库的版本对不上。Hector 的六个模块库在各自的清单里全部写着 `STATIC`，例如 `src/core/CMakeLists.txt` 第 1 行。Infinity 的 `CMakeLists.txt` 第 91 行更进一步，用 `-static-libstdc++ -static-libgcc` 把 C++ 标准库也静态链接进程序。

这份清单的后三段演示了对象库、接口库和导入目标，它们放在[目录、库和目标](targets.md)一篇里讲。下一篇是[一份清单里的四个时刻](phases.md)，也可以[返回分类](README.md)。
