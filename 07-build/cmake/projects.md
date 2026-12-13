# 七、拿着小工程读两份数据库清单

这一篇是阅读材料，带你拿前面做过的小实验去对照 Hector 和 Infinity 的真实清单。**第一遍学习可以跳过这一篇**，等到开始读[两份源码清单](../../source-guide/README.md)时再回来。读的时候不需要构建这两个数据库，只需要打开它们的清单文件。

下面分四道题。每道题先自己猜一个答案，再沿着命令去验证。

## 1. 为什么 Hector 的生成代码没有用上全部警告选项？

打开 [Hector 阅读指南](../../source-guide/Hector.md)，按开头的办法找到根目录的 `CMakeLists.txt`，从第 24 行的 `function(hector_target_defaults target)` 读起。这是 Hector 自己写的一个函数，每个目标创建以后都要调用它一次。对比两次调用。

```cmake
hector_target_defaults(hector_tests)
hector_target_defaults(hector_proto GENERATED)
```

第二次调用多了一个词 `GENERATED`。函数的形参只有一个 `target`，多出来的词由函数里的这一句来接。

```cmake
cmake_parse_arguments(PARSE_ARGV 1 _arg "GENERATED" "" "")
```

`cmake_parse_arguments` 是 CMake 提供的一个助手，专门用来解析「调用函数时多写的那些词」。先看前三个参数。`PARSE_ARGV 1` 表示跳过编号为 0 的那个参数，也就是目标名，从编号 1 开始解析。`_arg` 是一个前缀，解析结果会放进以它开头的变量里。

后面三对引号是三张名单。第一张列出「只要出现就算打开」的开关词，第二张列出「后面跟一个值」的词，第三张列出「后面可以跟多个值」的词。这里只有第一张名单里有一个 `GENERATED`，另外两张是空的，但是空引号不能省。

解析完以后，函数里就多了一个变量 `_arg_GENERATED`。

| 调用时写了什么 | `_arg_GENERATED` 的值 | 第 31 行的 `if(NOT _arg_GENERATED)` 里面会执行吗 |
| --- | --- | --- |
| `hector_tests` | 假 | 会。手写的代码加上 `-Wall -Wextra -Wpedantic -Werror`。 |
| `hector_proto GENERATED` | 真 | 不会。工具生成的代码不加这组警告。 |

`-Wall` 这几个参数打开一批编译警告，`-Werror` 把警告当成错误。它们由 `target_compile_options` 加到编译命令上。

> 📝 **工程经验**：对自己写的代码开最严格的警告，对工具生成的代码和第三方代码放宽，是工程里的普遍做法。生成的代码不归你修改，它触发的警告你修不了；如果还带着 `-Werror`，整个工程就会因为别人的代码而编不过。Hector 的 `proto/CMakeLists.txt` 第 29 行调用 `hector_target_defaults(hector_proto GENERATED)`，同一个文件第 2 行的注释写明了这样做的原因。

## 2. 哪个文件变了，Hector 会重新生成消息类？

打开 Hector 的 `proto/CMakeLists.txt`，找到第 13 行开始的 `add_custom_command`。把它和[复制文件的小实验](options.md)一项一项对照。

| 小实验里 | Hector 里 |
| --- | --- |
| 输入是 `settings.h.in`。 | 输入写在第 22 行的 `DEPENDS` 后面，有三样：协议文件、协议编译器、gRPC 插件。 |
| 输出是 `copy.txt`。 | 输出是第 7 到 11 行算出来的四个文件，都在构建目录的 `gen/hector/v1` 下面。 |
| 一条 `COMMAND` 做复制。 | 两条 `COMMAND`。第一条创建目录，第二条启动协议编译器 `protobuf::protoc`。 |
| 请求 `s07_copy` 时才执行。 | 第 26 行的 `add_library(hector_proto STATIC ...)` 把四个输出文件当作源文件，所以编译这个库之前会先执行。 |

答案是：协议文件 `hector.proto` 改动以后，下一次构建会重新生成四个文件。协议编译器和插件本身变了也会触发重新生成，因为它们也写在 `DEPENDS` 里。

第二条 `COMMAND` 里有三个参数值得认一下。`--proto_path` 告诉协议编译器从哪里读协议文件，`--cpp_out` 和 `--grpc_out` 告诉它把两类生成文件写到哪里。

遇到 `hector.pb.h` 找不到的报错时，先确认自己看的是哪一个构建目录，再去看生成这一步有没有报错。这个文件只存在于构建目录，源目录里没有。

## 3. Hector 怎样一次检查所有源文件？

Hector 根清单第 7 行是 `list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")`。`CMAKE_MODULE_PATH` 是一个目录名单，`include(名字)` 会到这些目录里找同名的 `.cmake` 文件。加了这一行以后，第 16 行的 `include(HectorTooling)` 才能读到 `cmake/HectorTooling.cmake`。

打开这个文件，从第 17 行读起，分四步看。

**第一步，收集文件。** `foreach(dir src tests bench)` 让变量依次取三个目录名。每一轮用 `file(GLOB_RECURSE ... CONFIGURE_DEPENDS ...)` 在这个目录里按通配符找文件。这条命令的行为和利弊，在[清单的语法](language.md)一篇的实验四里亲手试过。

**第二步，整理名单。** `list(APPEND ...)` 把三轮的结果合在一起，`list(FILTER ... EXCLUDE REGEX ...)` 再去掉不需要的项。这两个子命令在 [list.cmake](list.cmake) 的实验里用过。

**第三步，给每个文件起一个目标名。** `file(RELATIVE_PATH ...)` 把很长的完整路径变成从工程根目录算起的短路径。`string(MAKE_C_IDENTIFIER ...)` 再把路径里的斜线和点换成下划线，例如 `tidy_src/a.cpp` 变成 `tidy_src_a_cpp`，这样才能当作目标名使用。

**第四步，把它们串起来。** 每个文件得到一个负责检查它的自定义目标。`add_dependencies(hector_tidy_check ${target})` 声明「构建 `hector_tidy_check` 之前，先构建这个检查目标」。于是只要请求 `hector_tidy_check` 这一个名字，全部文件都会被检查。

`add_dependencies` 只规定先后顺序，不涉及链接。`tests/server/CMakeLists.txt` 第 8 行的 `add_dependencies(hector_server_tests hectord)` 也是这个意思：测试程序运行时要启动服务程序，所以要求先把服务程序编出来，但是测试程序并不链接它。想知道「谁用了谁的函数」，要看 `target_link_libraries`。

### 文件已经编过了，怎样再看一次编译参数？

第二次构建时即使加了 `--verbose`，屏幕上也只有 `ninja: no work to do.`，因为这次没有任何命令被执行。想随时查看每个源文件的编译命令，可以让 CMake 把它们写成一个文件。

在课程根目录执行下面两行。第一行重新配置，第二行用 `grep -F` 找出含有指定路径的那一条记录。

```bash
cmake -S . -B build/study -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
grep -F '07-build/01-pair/square.cpp' build/study/compile_commands.json
```

`CMAKE_EXPORT_COMPILE_COMMANDS` 让 CMake 在生成时刻顺便写出 `compile_commands.json`，里面每个源文件一条记录。在找到的记录里能看到 `-std=c++20`、`-o` 后面的目标文件名和 `-c` 后面的源文件名。这个文件只记编译命令，不记链接命令。

> 📝 **工程经验**：代码检查工具、编辑器的代码补全都需要知道「每个文件是用什么参数编译的」，`compile_commands.json` 就是它们读取这份信息的统一格式，所以很多工程默认打开它。Hector 的 `CMakePresets.json` 第 16 行在所有预设共用的 `base` 里打开了这个开关，`cmake/HectorTooling.cmake` 里调用 `clang-tidy` 时用 `-p` 参数指向构建目录，检查工具就到那里去找这个文件。

## 4. Infinity 的 unit_test 为什么在磁盘上叫 test_main？

打开 [Infinity 阅读指南的工程部分](../../source-guide/Infinity.md#build)，找到根目录的 `CMakeLists.txt` 和 `src/CMakeLists.txt`。Infinity 要求 C++23 和 Ninja，它的官方文档写明只能在 Linux 上原生构建，所以这一题只读不运行。

根清单的前 33 行都在为 vcpkg 和工具链文件做准备，它们为什么必须写在 `project()` 之前，[工具链文件和 vcpkg](toolchain.md)一篇用实验解释过。这里从别的地方挑七处来读，每一处都对应前面做过的一个实验。

**第 1 行，`cmake_minimum_required(VERSION 4.0.3...4.3.4)`。** 三个点是版本区间的写法。它的意思是至少需要 4.0.3，并且「按 4.3.4 那时候的行为来解释清单」。它不限制用更高的版本来运行。Hector 第 1 行的 `3.28...3.31` 读法相同。

**第 3 行，`cmake_policy(SET CMP0167 OLD)`。** CMake 每次改变某个行为，都会给这次改变编一个号，叫作策略，让老工程可以选择继续用旧行为。这一行对查找 Boost 的方式选择了旧行为。想知道某个策略具体管什么，执行 `cmake --help-policy CMP0167`。

**第 55 到 57 行，读取编译器的版本。** `execute_process` 在配置时刻启动编译器并读取它打印的版本文字，`string(REGEX REPLACE ...)` 从这段文字里取出版本号，下一行的 `if` 立刻用它做判断。这正是[四个时刻](phases.md)一篇里「配置时刻」的典型用法。

**第 66 行和第 140 行，目录级的写法。** `set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall ...")` 和 `include_directories(...)` 都是对整个目录生效的老写法，作用范围见[目录、库和目标](targets.md)一篇的最后一节。

**`src/CMakeLists.txt` 第 1 行，`configure_file`。** 它从模板 `compilation_config.cppm.in` 生成一个模块文件。注意它的第二个参数写的是源目录，这和课程练习把结果放进构建目录的做法不同，所以这个生成的文件会出现在源目录里。

**`src/CMakeLists.txt` 第 5 到 34 行，通配符收集源文件。** 这里连续用了五次 `file(GLOB_RECURSE ... CONFIGURE_DEPENDS ...)`，后面还有很多组。Infinity 的源文件名单完全靠通配符得到，所以新增一个源文件时不用改清单。

**`src/CMakeLists.txt` 第 376 行起，`target_link_directories`。** 它给链接器补充「到哪些目录里找库文件」，对应链接命令里的 `-L` 参数。`target_include_directories` 则是给编译器补充找头文件的目录，对应 `-I`。这两条命令的名字很像，管的是两个不同的阶段。

现在回答标题里的问题。找到第 422 行。

```cmake
set_target_properties(unit_test PROPERTIES OUTPUT_NAME test_main)
```

`OUTPUT_NAME` 属性只改变最终文件的名字，目标名仍然是 `unit_test`。这和课程里 `s07_options` 生成的文件叫 `score` 是同一个道理，见[开关和头文件实验](options.md)。

最后用两个问题检查自己。第一个问题：如果把 `test_main` 这几个字改成别的名字，第 423 行的 `add_dependencies(unit_test ...)` 需不需要跟着改？不需要，因为它引用的是目标名。第二个问题：想找生成出来的 `compilation_config.cppm`，应该去源目录还是构建目录？要看 `configure_file` 的第二个参数，这一次它指向源目录。

[回到命令分类](README.md) · [回到两份源码清单](../../source-guide/README.md)
