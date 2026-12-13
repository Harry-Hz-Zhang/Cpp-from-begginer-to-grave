# 十一、构建类型、检查器和预设

同一份源码可以编出很不一样的程序。有的方便调试，有的跑得快，有的会在你越界访问内存时立刻停下来报告。这一篇讲三件事：`CMAKE_BUILD_TYPE` 到底改变了什么，三种检查器怎样在 CMake 里打开，真实工程怎样用预设把这些选择固定下来。

## Debug 和 Release 差在哪几个参数

打开 [12-build-types](../12-build-types) 目录的 [mode.cpp](../12-build-types/mode.cpp)。它用两个预处理判断，报告编译自己时命令行上有没有 `-DNDEBUG`，以及编译器有没有打开优化。

用五个构建目录分别配置。第一个故意不传构建类型。

```bash
cmake -S 07-build/12-build-types -B build/type-empty -G Ninja
cmake -S 07-build/12-build-types -B build/type-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake -S 07-build/12-build-types -B build/type-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake -S 07-build/12-build-types -B build/type-relwithdebinfo -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake -S 07-build/12-build-types -B build/type-minsizerel -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel
```

再逐个构建并运行。下面以 Release 为例，把目录名换掉就是另外四个。`--verbose` 让你看到编译命令。

```bash
cmake --build build/type-release --target s07_mode --verbose
./build/type-release/s07_mode
```

本机五次的结果如下。「多出来的编译参数」一列来自 `--verbose` 显示的编译命令。

| `CMAKE_BUILD_TYPE` | 多出来的编译参数 | 程序的输出 |
| --- | --- | --- |
| 不传 | 没有 | `NDEBUG=无 优化=关` |
| `Debug` | `-g` | `NDEBUG=无 优化=关` |
| `Release` | `-O3 -DNDEBUG` | `NDEBUG=有 优化=开` |
| `RelWithDebInfo` | `-O2 -g -DNDEBUG` | `NDEBUG=有 优化=开` |
| `MinSizeRel` | `-Os -DNDEBUG` | `NDEBUG=有 优化=开` |

这几个参数各管一件事。

- `-g` 让编译器把调试信息写进目标文件。有了它，调试器才能把机器指令对应回源代码的行号和变量名。
- `-O2`、`-O3` 让编译器做优化，数字越大做得越多。`-Os` 表示优先让程序变小。不写时等于 `-O0`，也就是不优化。
- `-DNDEBUG` 定义一个宏。标准库的 `assert` 看到这个宏就不再做检查，所以 Release 构建里的 `assert` 不会生效。

**不传构建类型时，`CMAKE_BUILD_TYPE` 是空的，两类参数都没有。** 这样编出来的程序既不方便调试，也没有优化。如果你在调试时发现断点处看不到变量，先检查这个构建目录配置时有没有写 `-DCMAKE_BUILD_TYPE=Debug`。

这些参数保存在四个缓存变量里，可以用下面的命令查看。

```bash
grep CMAKE_CXX_FLAGS_ build/type-debug/CMakeCache.txt | grep -v ADVANCED
```

> 📝 **工程经验**：构建类型为空是一个容易被忽略的状态，所以不少工程会在清单里兜底。Infinity 的 `CMakeLists.txt` 第 212 到 221 行检查 `if (NOT CMAKE_BUILD_TYPE)`，为空时把它强制设成 `RelWithDebInfo` 或 `Debug`。它的第 229 到 242 行没有使用 CMake 的默认参数，而是自己把 `-O3 -DNDEBUG`、`-O2 -g -DNDEBUG`、`-O0 -g` 追加进 `CMAKE_CXX_FLAGS`，读到那里时可以对照上面这张表。

## 检查器：让错误当场现形

目录里还有三个故意写错的小程序。它们只登记了可执行文件，没有登记成测试，所以不会影响课程的测试结果。

| 程序 | 源文件 | 里面的错误 |
| --- | --- | --- |
| `s07_over` | [over.cpp](../12-build-types/over.cpp) | 数组只有 3 个元素，却去读下标 3。 |
| `s07_wrap` | [wrap.cpp](../12-build-types/wrap.cpp) | 给最大的 `int` 再加 1，有符号整数溢出了。 |
| `s07_race` | [race.cpp](../12-build-types/race.cpp) | 两个线程不加保护地修改同一个变量。线程在第 8 章讲，这里先照着运行。 |

先用普通方式构建并运行前两个。

```bash
cmake --build build/type-debug
./build/type-debug/s07_over
./build/type-debug/s07_wrap
```

两个程序都安静地打印了一个数字，然后正常退出。本机第一个打印 0，第二个打印 -2147483648。程序明明有错，却没有任何提示，这正是这类错误危险的地方。第一个程序读到的是数组后面恰好放着的内容，换一次运行或换一台机器，结果都可能不同。

**检查器**是编译器提供的一种功能，英文叫 sanitizer。打开以后，编译器会在程序里插入额外的检查代码，程序运行到出错的那一行时就会报告。常用的有三种。

| 检查器 | 编译参数 | 能发现什么 |
| --- | --- | --- |
| 地址检查器，缩写 ASan | `-fsanitize=address` | 越界读写、使用已经释放的内存、重复释放。 |
| 未定义行为检查器，缩写 UBSan | `-fsanitize=undefined` | 有符号整数溢出、空指针解引用等一部分未定义行为。 |
| 线程检查器，缩写 TSan | `-fsanitize=thread` | 多个线程没有同步地访问同一块内存。 |

[清单](../12-build-types/CMakeLists.txt)用一个缓存变量 `S07_SANITIZE` 来选择检查器，关键的两行如下。

```cmake
target_compile_options(${broken} PRIVATE -fsanitize=${S07_SANITIZE} -fno-omit-frame-pointer -g)
target_link_options(${broken} PRIVATE -fsanitize=${S07_SANITIZE})
```

`target_compile_options` 给编译命令加参数，`target_link_options` 给链接命令加参数。检查器两处都要加：编译时要插入检查代码，链接时要接上检查器自己的运行库。只加前一条，链接会因为找不到运行库里的函数而失败。

用三个新目录分别打开三种检查器。

```bash
cmake -S 07-build/12-build-types -B build/asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DS07_SANITIZE=address
cmake --build build/asan && ./build/asan/s07_over
```

本机一次运行的报告开头如下。进程号和内存地址每次运行都不同，后面还有一大段内存示意图，这里没有贴。

```text
==63038==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x60200000095c at pc 0x000102ca53c0 bp 0x00016d159380 sp 0x00016d159378
READ of size 4 at 0x60200000095c thread T0
    #0 0x000102ca53bc in main over.cpp:7
    #1 0x0001993a0d78 in start+0x19f8 (dyld:arm64e+0x31d78)

0x60200000095c is located 0 bytes after 12-byte region [0x602000000950,0x60200000095c)
allocated by thread T0 here:
    #0 0x000103484268 in _Znam+0x74 (libclang_rt.asan_osx_dynamic.dylib:arm64e+0x50268)
    #1 0x000102ca5244 in main over.cpp:5
    #2 0x0001993a0d78 in start+0x19f8 (dyld:arm64e+0x31d78)

SUMMARY: AddressSanitizer: heap-buffer-overflow over.cpp:7 in main
```

从上往下读。错误类型是堆缓冲区溢出。出错的动作是在 `over.cpp` 第 7 行读了 4 个字节。被读的位置紧跟在一块 12 字节的内存后面，这块内存是第 5 行分配的，也就是那个装着 3 个 `int` 的数组。程序随后被终止，退出码不是 0。

另外两种检查器的用法相同，只换变量的值和要运行的程序。

```bash
cmake -S 07-build/12-build-types -B build/ubsan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DS07_SANITIZE=undefined
cmake --build build/ubsan && ./build/ubsan/s07_wrap
cmake -S 07-build/12-build-types -B build/tsan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DS07_SANITIZE=thread
cmake --build build/tsan && ./build/tsan/s07_race
```

未定义行为检查器在本机报告的第一行如下，开头是源文件的完整路径，这里做了缩短。它指出第 7 行第 20 列的加法溢出了，然后程序继续运行并打印结果。

```text
.../12-build-types/wrap.cpp:7:20: runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'
```

线程检查器的报告很长，先只看下面三处。它说两个线程都在 `race.cpp` 第 10 行写了同一个位置，这个位置是全局变量 `counter`。读懂这份报告需要第 8 章的知识，现在只要知道它是这样打开的。

```text
WARNING: ThreadSanitizer: data race (pid=24722)
  Write of size 4 at 0x0001041a4000 by thread T2:
    #0 add_many() race.cpp:10 (s07_race:arm64+0x100001300)
```

**地址检查器和线程检查器不能同时打开。** 它们各自都要接管程序的内存，互相冲突。地址检查器和未定义行为检查器可以一起开，写成 `-fsanitize=address,undefined`。

> 📝 **工程经验**：检查器会让程序慢几倍，所以只在开发和测试时打开，发布用的构建不带它。真实工程通常用一个开关配两条命令来控制，并且在配置时就拒绝互相冲突的组合。Hector 的 `cmake/HectorSanitizers.cmake` 第 4 到 7 行发现两个开关同时打开时直接报错，第 19 到 20 行给每个目标成对地加上 `target_compile_options` 和 `target_link_options`，写法和这里的清单相同。Infinity 的 `CMakeLists.txt` 第 225 到 227 行定义了三个对应的开关，第 258 到 259 行用的是目录级的 `add_compile_options` 和 `add_link_options`，这两条命令见[目录、库和目标](targets.md)一篇的最后一节。

## 用预设把选择固定下来

构建类型、编译器、检查器开关加在一起，配置命令会变得很长。[终端参数](terminal.md)一篇已经用 `04-options` 讲过预设文件 `CMakePresets.json` 的基本字段，[从零搭工程](../05-from-scratch/README.md)的第五步也写了一份最小的预设。这里对照 Hector 的预设文件，补上几个真实工程常用的字段。

| 字段 | Hector 里的位置 | 它起什么作用 |
| --- | --- | --- |
| `cmakeMinimumRequired` | 第 3 到 7 行 | 声明读这份预设文件至少需要哪个版本的 CMake。 |
| `hidden` | 第 11 行 | 值为 `true` 的预设只用来被别的预设继承，`cmake --list-presets` 不会列出它。Hector 的 `base` 就是这样，它统一规定了生成器、构建目录和编译器。 |
| `displayName` | 第 21、31、41 行 | 给人看的名字，供图形界面的工具显示。 |
| `environment` | 第 74 到 77 行 | 运行测试时设置的环境变量。Hector 用它给检查器传运行参数。 |
| `filter` | 第 92 到 96 行 | 只运行名字匹配的测试。Hector 的 `tsan` 测试预设只跑名字里带 `Concurrent` 的用例。 |

Hector 的三个预设把构建类型和检查器绑成了固定组合：`debug` 是 Debug 加地址检查器和未定义行为检查器，`release` 是 Release 并且不开检查器，`tsan` 是 RelWithDebInfo 加线程检查器。线程检查器搭配带优化的构建，是因为并发测试要跑很多轮，不优化会太慢，而 `-g` 又保证报告里仍然有行号。

预设文件一般提交到仓库，让所有人用同一组配置。只属于你自己电脑的设置，例如某个库在你机器上的路径，可以写在同目录的 `CMakeUserPresets.json` 里。CMake 会同时读取这两个文件，后一个文件通常不提交。

**动手验证 `hidden`。** 下面的命令在临时目录里复制一份从零搭工程的成品，往预设文件里加一个隐藏的基础预设，再列出预设。

```bash
lab="$(mktemp -d)" && cp -R 07-build/05-from-scratch/. "$lab/"
cat > "$lab/CMakePresets.json" <<'JSON'
{
  "version": 6,
  "configurePresets": [
    { "name": "base", "hidden": true, "generator": "Ninja", "binaryDir": "${sourceDir}/build/${presetName}" },
    { "name": "debug", "inherits": "base", "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug" } },
    { "name": "release", "inherits": "base", "cacheVariables": { "CMAKE_BUILD_TYPE": "Release" } }
  ]
}
JSON
cmake -S "$lab" --list-presets
```

输出只列出 `debug` 和 `release`，没有 `base`。

下一篇是[工具链文件和 vcpkg](toolchain.md)，也可以[返回分类](README.md)。
