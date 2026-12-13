# 一、终端里每个参数交给谁？

在 CLion 的「终端」窗口输入 `pwd`，它会打印当前所在目录。再输入 `ls`，应该同时看到 `CMakeLists.txt`、`01-clion` 和 `07-build`。如果只看见 `main.cpp` 和 `square.cpp`，你还在子目录里。后面的 `.` 代表当前目录，站错位置，CMake 就会去读另一份清单。

## 第一次准备工程

```bash
cmake -S . -B build/study -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

从左往右读。`cmake` 是程序名，后面每一组都在回答一个问题。参数区分大小写。

| 写法 | 这次告诉了 CMake 什么？ | 怎样确认？ |
| --- | --- | --- |
| `-S <源目录>` | `-S .` 让它从当前目录读最外层清单。 | 找不到 `CMakeLists.txt` 时先看 `pwd`。 |
| `-B <构建目录>` | `-B build/study` 指定保存中间文件和结果的地方，目录不存在时会创建。 | 看最后一行 `Build files have been written to` 后面的路径。 |
| `-G <生成器>` | `Ninja` 让它为 Ninja 写规则。名字带空格时要用引号包起来。省略时使用平台的默认生成器，本机的默认值是 `Unix Makefiles`，构建输出的样子会和课程里的完全不同，所以课程的命令都写了 `-G Ninja`。 | 这里会出现 `build/study/build.ninja`。 |
| `-D名字[:类型]=值` | 把一个值记到这份构建目录的缓存里。如 `-DLEARN_RPC:BOOL=OFF`。方括号表示类型可以省略，实际不用输入方括号。 | 再次配置时即使省掉这个参数，值通常也还在。 |
| `-DCMAKE_BUILD_TYPE=Debug` | 这是上面写法的一个具体例子。单配置 Ninja 在配置时选定 Debug。不传时这个变量是空的，既没有调试信息也没有优化，见[构建类型](configs.md)。 | 调试时能看到源代码行号和更多局部变量。 |

`-D` 可以写多次，每次给一个名字赋值。路径带空格时写成 `-DLESSON_DEPS="/一个有 空格的目录"`，终端会把它作为一个参数传过去。`-D` 前面这个短横线属于命令行。写在清单中的 `set(...)` 有自己的语法。

## 只做需要的那一个程序

```bash
cmake --build build/study --target s07_pair --parallel 4 --verbose
./build/study/07-build/01-pair/s07_pair
```

`--build` 后面紧跟**构建目录**。这里已经记住源目录和生成器。`--target` 后面跟目标名，可以连续写多个，例如 `--target s07_app s07_check`。省略时构建默认集合。`--parallel 4` 允许最多四个构建任务同时工作，也能写作 `-j 4`。`--verbose` 让你看到真实的编译和链接命令。它只显示这一次真正执行的命令，如果你之前已经把整个课程构建过，这里只会看到 `ninja: no work to do.`。这时先执行 `touch 07-build/01-pair/main.cpp` 更新文件的修改时间，再构建一次，命令就出现了。

第一次构建时找两处 `-c`，分别对应 `main.cpp` 和 `square.cpp`。最后的链接命令里能找到两个 `.o` 文件。第二行 `./` 表示从当前目录出发，真正运行那个文件，结果应该是 25。只执行第一行不会打印 25。

再敲一次第一行，若显示 `ninja: no work to do.`，说明现有结果已经够新。把 [main.cpp](../01-pair/main.cpp) 的 5 改成 6，再跑这两行。只有发起调用的文件需要重编，链接后得到 36。把它改回 5 并重新构建，才能继续用原来的测试。

## 工具记住了什么？

```bash
cmake -N -LAH build/study
cmake --build build/study --target help
```

第一行的 `-N` 只读取现有缓存，`-L` 列出缓存选项，`A` 包括高级项，`H` 附上帮助文字。可以在输出里搜 `LEARN_MODULES`。第二行让这里使用的 Ninja 显示可请求的目标。要查一个程序的来源，可以在 CLion 里按 `⌘⇧F` 全工程搜索 `add_executable(s07_pair`。

| 出现这种情况时 | 你可以怎样处理？ |
| --- | --- |
| 修改了源文件中的数值。 | 重新构建对应目标即可。 |
| 修改了清单或增加了目标。 | 重做第一条配置命令。CLion 中用「重新加载 CMake 项目」。 |
| 想比较 Release 和 Debug。 | 用 `-B build/release -DCMAKE_BUILD_TYPE=Release` 建另一份。Xcode 等多配置生成器通常在构建时用 `--config Release`，CTest 对应 `-C Release`。 |
| 想换编译器或生成器。 | 用新目录，例如 `-B build/llvm`，第一次配置就指定 `-DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++`。先确认路径存在。 |
| 只想重编构建产物。 | `cmake --build build/study --clean-first` 会先清理该构建的已有产物再构建，缓存仍在。 |
| 确实要丢弃原来的配置选择。 | `cmake --fresh -S . -B build/study -G Ninja` 会移除该目录里的 `CMakeCache.txt` 和相关 `CMakeFiles` 后重新配置。保留实验结果时用新目录更方便。 |

## 为什么 Hector 有一个预设文件？

每次都要记住生成器、构建目录和一串开关很麻烦。预设就是给一组参数起个名字。打开课程自己的 [CMakePresets.json](../04-options/CMakePresets.json)，先找 `plain`，再找 `detail`。

```bash
(
  cd 07-build/04-options
  cmake --list-presets
  cmake --preset detail
  cmake --build --preset detail
  ctest --preset detail
  ./build/detail/score
)
```

外面一对小括号让 `cd` 只在这一组命令里生效。这个练习自带清单和预设，要在它自己的目录运行。最后会看到 `3 x 2 = 6`。

* `version` 是 JSON 文件格式的版本。`configurePresets` 里的 `plain` 选定 Ninja、Debug 和简单输出。`detail` 用 `inherits` 继承它，然后只把 `LESSON_VERBOSE` 改为 `ON`。
* `binaryDir` 里的 `${sourceDir}` 是这个工程的位置，`${presetName}` 是当前预设名。继承后这里得到 `build/detail`。这两个名字由预设文件解释。
* `buildPresets` 指向要用的配置，`targets` 选 `s07_options`。`testPresets` 也指向这份配置。三处都叫 `detail` 便于记忆，每条命令查的是自己那一组。只写了配置预设 `plain` 时，构建要用 `cmake --build build/plain`。

全部参数按用途整理成了一张[命令行速查表](cheatsheet.md)。Hector 的预设文件还用到了 `hidden`、`displayName`、`environment`、`filter` 几个字段，它们在[构建类型、检查器和预设](configs.md)一篇里对照着讲。

可对照 [CMake 命令行手册](https://cmake.org/cmake/help/latest/manual/cmake.1.html)和[预设格式](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html)。接下来读[清单里的语法](language.md)，或[返回命令分类](README.md)。
