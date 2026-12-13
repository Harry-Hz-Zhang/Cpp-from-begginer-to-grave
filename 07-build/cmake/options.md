# 四、改一个开关，为什么 C++ 的输出就变了？

这次只用 [04-options](../04-options/CMakeLists.txt) 这个小工程。两次都编译同一个 [main.cpp](../04-options/main.cpp)。第一次只输出 `6`，第二次输出 `3 x 2 = 6`。中间不用改 C++ 文件。

## 先跑第一遍

从课程根目录执行下面的命令。虽然 `04-options` 平时属于第七章，它自己也写了 `project`，所以可以单独当成最外层工程。这样构建目录里只有这道题。

读清单开头的 `if(PROJECT_IS_TOP_LEVEL)` 时，先问一句，最外面的 `CMakeLists.txt` 是哪一份？这次 `-S` 指向 `04-options`，条件为真，它自己调用 `enable_testing()`。从课程根目录用 `-S .` 配置时，它是子工程，条件为假。那时总清单已经启用了测试。

```bash
cmake -S 07-build/04-options -B build/switch -G Ninja -DLESSON_VERBOSE=OFF
cat build/switch/settings.h
cmake --build build/switch --target s07_options --verbose
./build/switch/score
ctest --test-dir build/switch -V
```

`cat` 打印文件内容。注意，第二行执行时还没开始编译，你已经能看到下面两行。

```cpp
#define POINTS 3
#define LESSON_VERBOSE 0
```

### 这两行从哪儿来？

```cmake
option(LESSON_VERBOSE "Print the calculation before the answer" OFF)
set(POINTS 3)
configure_file(settings.h.in settings.h @ONLY)
```

`option(变量名 "给人看的说明" 默认值)` 定义一个开关，默认值省略时为 OFF。它通常在缓存里留下一条 BOOL 记录。`set(POINTS 3)` 则是普通赋值，每次读到这里都设为 3。

打开[模板](../04-options/settings.h.in)。`configure_file(输入文件 输出文件 @ONLY)` 从当前源码目录读模板，把结果写入当前构建目录。模板里的 `@POINTS@` 被换成 3。`@ONLY` 让普通变量替换只识别 `@名字@`，保留文件里可能另有用途的 `${名字}`。特殊写法 `#cmakedefine01 LESSON_VERBOSE` 仍会按开关值写成 0 或 1。

### C++ 怎么读到它？

```cmake
target_include_directories(s07_options PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(s07_options PRIVATE FACTOR=2)
set_target_properties(s07_options PROPERTIES OUTPUT_NAME score)
```

第一行让 `#include "settings.h"` 找到刚生成的文件。第二行把一个宏交给编译器。看刚才的 `--verbose` 输出，会找到 `-DFACTOR=2`。预处理时，`POINTS * FACTOR` 变成 `3 * 2`。`#if LESSON_VERBOSE` 此时读到 0，直到 `#endif` 的打印语句都不参加编译。

同样写着 `-D`，`cmake -DLESSON_VERBOSE=OFF` 设置的是 CMake 缓存，编译命令里的 `-DFACTOR=2` 设置的是 C++ 宏。前一个值能被 C++ 读到，靠的是这里额外生成的头文件。

第三行的常用形式是 `set_target_properties(目标... PROPERTIES 属性名 值 属性名 值 ...)`。这里改的是输出文件的名字。构建时仍填 `--target s07_options`，运行时要找 `score`。如果从总工程构建，路径会多几层，变成 `./build/study/07-build/04-options/score`。

## 再跑一遍，这次保留算式

```bash
cmake -S 07-build/04-options -B build/switch -DLESSON_VERBOSE=ON
cat build/switch/settings.h
cmake --build build/switch --target s07_options
./build/switch/score
ctest --test-dir build/switch -V
```

这次头文件第二行变成了 `#define LESSON_VERBOSE 1`，所以多编译了一句输出，结果是 `3 x 2 = 6`。清单里同一个开关也为 CTest 选了另一条检查规则。两次结果都能通过各自的测试。

接着只执行下面两句，故意不再指定开关。

```bash
cmake -S 07-build/04-options -B build/switch
cmake -N -L build/switch
```

能看到 `LESSON_VERBOSE:BOOL=ON`。默认值只在需要初始值时发挥作用。要回到简单输出，再跑第一组命令，明确给出 OFF。修改生成的 `settings.h` 只能暂时改变文件，下一次配置仍会按模板重新生成。

## 有的文件为什么要等到构建时才出现？

在同一个构建目录里继续操作。

```bash
cmake --build build/switch --target s07_copy
cat build/switch/copy.txt
cmake --build build/switch --target s07_copy
```

第一次提示 `Generating copy.txt`，打开后还能看到原样的 `@POINTS@`。第二次会看到 `ninja: no work to do.`。这一份只复制，没替换变量。

```cmake
add_custom_command(
    OUTPUT copy.txt
    COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_CURRENT_SOURCE_DIR}/settings.h.in" copy.txt
    DEPENDS settings.h.in
    VERBATIM)
add_custom_target(s07_copy DEPENDS copy.txt)
```

* `OUTPUT` 说这条规则会产生哪个文件。这里的相对路径从当前构建目录算起。
* `COMMAND` 后面是要启动的程序和参数。`${CMAKE_COMMAND}` 指向正在用的 CMake。`-E copy` 用它自带的复制功能，后面依次是从哪里复制、复制到哪里。
* `DEPENDS` 告诉构建工具要比较哪个输入文件。这里的模板在源目录。模板变新或输出消失时，构建工具需要再做一次复制。`VERBATIM` 让 CMake 为构建工具正确转义各个参数。
* `add_custom_target` 给这件事起了个可以请求的名字。这个目标本身没有同名产物。它依赖的文件有时间记录，所以第二次请求可以跳过复制。这里没有写 `ALL`，默认构建不会主动请求它。

想一想，Hector 把协议生成的四个文件放在 `OUTPUT`，把原始协议放在 `DEPENDS`，改协议之后会发生什么？可以先读[测试](tests.md)，也可以直接看[协议代码的生成过程](packages.md)，或[返回分类](README.md)。
