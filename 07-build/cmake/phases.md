# 九、一份清单里的四个时刻

你在清单里写了 `message(STATUS "$<TARGET_FILE:app>")`，想打印程序的路径，屏幕上却原样出现了一对尖括号。你在 `add_custom_command` 里写了一条命令，重新配置以后发现它根本没有执行。这两件事的原因相同：**清单里的命令并不都在同一个时刻生效。**

## 从敲下 cmake 到程序跑起来

中间一共有四个时刻。

| 时刻 | 谁在工作 | 由哪条终端命令触发 |
| --- | --- | --- |
| 配置 | CMake 从上到下逐行读清单，执行每条命令，记下有哪些目标。 | `cmake -S ... -B ...` |
| 生成 | CMake 读完全部清单以后，把记下的内容写成 `build.ninja`。 | 同一条命令，紧跟在配置之后。 |
| 构建 | Ninja 照着 `build.ninja` 调用编译器和链接器。 | `cmake --build ...` |
| 运行 | 操作系统启动编好的程序。 | 直接执行程序，或者 `ctest`。 |

配置和生成由同一条命令完成，所以平时很容易把它们当成一件事。区别在于：配置进行到一半时，后面的清单还没有读，CMake 还不知道一个目标最终会放在哪里；生成开始时，全部信息才齐全。

## 给每个时刻安排一句话

打开 [09-phases 的清单](../09-phases/CMakeLists.txt)。下面是它的主体，每一句输出都带着所属时刻的标签。

```cmake
message(STATUS "[配置] CMake 正在逐行读这份清单")
execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "[配置] execute_process 在读到这一行时立刻运行")

add_executable(s07_phases hello.cpp)

message(STATUS "[配置] 此刻打印生成器表达式：$<TARGET_FILE:s07_phases>")

file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/where.txt" CONTENT "$<TARGET_FILE:s07_phases>\n")

add_custom_command(TARGET s07_phases POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E echo "[构建] 刚刚链接出 $<TARGET_FILE_NAME:s07_phases>"
    VERBATIM)
```

这里有三个前面没有细讲的写法。

- `execute_process(COMMAND 程序 参数...)` 让 CMake 在读到这一行时立刻启动一个程序，并等它结束。
- `$<TARGET_FILE:目标名>` 是一个**生成器表达式**，意思是「这个目标最终生成的文件的完整路径」。凡是写成 `$<...>` 的都是生成器表达式。
- `file(GENERATE OUTPUT 文件 CONTENT 内容)` 请 CMake 在生成时刻写出一个文件。

[hello.cpp](../09-phases/hello.cpp) 只有一行输出 `[运行] hello`。

**先猜每句话会在下面哪一步出现，再依次执行。** 这个目录可以单独配置。

```bash
cmake -S 07-build/09-phases -B build/phases -G Ninja     # 第一步
ls build/phases; cat build/phases/where.txt              # 第二步
cmake --build build/phases                               # 第三步
cmake --build build/phases                               # 第四步
./build/phases/s07_phases                                # 第五步
```

第一步的输出里有下面五行，其余是检测编译器的信息。

```text
-- [配置] CMake 正在逐行读这份清单
[配置] execute_process 在读到这一行时立刻运行
-- [配置] 此刻打印生成器表达式：$<TARGET_FILE:s07_phases>
-- Configuring done (0.2s)
-- Generating done (0.0s)
```

`message` 和 `execute_process` 都在配置时执行。第三行原样显示了尖括号，因为配置时生成器表达式还只是一段普通文字。最后两行正好对应配置结束和生成结束。

第二步的 `ls` 能看到 `CMakeCache.txt`、`build.ninja` 和 `where.txt`，但是没有 `s07_phases`。`where.txt` 里是一条以 `build/phases/s07_phases` 结尾的完整路径。这说明生成时刻已经把尖括号算成了真实路径，而此时一行 C++ 都还没有编译。

第三步的输出如下。

```text
[1/2] Building CXX object CMakeFiles/s07_phases.dir/hello.cpp.o
[2/2] Linking CXX executable s07_phases
[构建] 刚刚链接出 s07_phases
```

`add_custom_command` 里的命令在配置时只是被写进了规则，到构建时才由 Ninja 执行。`POST_BUILD` 表示在这个目标链接完成之后执行。

第四步只显示 `ninja: no work to do.`。没有输入发生变化，构建时刻的命令不会重复执行。

第五步打印 `[运行] hello`。这句话写在 C++ 里，前三个时刻都不会打印它。

**改一处，先猜再运行。** 在清单的 `add_executable` 那一行上面，加一行 `message(STATUS "[配置] 目标存在吗：$<TARGET_EXISTS:s07_phases>")`，然后重新执行第一步。先猜这一行会打印 0、1，还是别的东西。实际打印的仍然是尖括号原文。只要是 `message`，生成器表达式就不会被计算。试完把这一行删掉。

## 读真实清单时对号入座

| 清单里的写法 | 在哪个时刻生效 | 判断依据 |
| --- | --- | --- |
| `message`、`set`、`if`、`option`、`find_package`、`execute_process`、`configure_file` | 配置 | CMake 读到就做，结果马上能用在下一行。 |
| `$<...>` 生成器表达式、`file(GENERATE ...)` | 生成 | 需要等全部清单读完，才知道目标的最终信息。 |
| `add_custom_command`、`add_custom_target` 里的 `COMMAND`，以及全部编译和链接 | 构建 | 由 Ninja 按规则执行，输入没变就跳过。 |
| `add_test` 登记的命令 | 运行 | 执行 `ctest` 时才启动。 |

> 📝 **工程经验**：真实清单常常把几个时刻的命令写在一起，分不清时刻就会出现「明明写了却没执行」的困惑。Hector 的 `proto/CMakeLists.txt` 是一个三个时刻并存的例子：第 4 到 11 行的 `set` 在配置时算出路径；第 20 行的 `$<TARGET_FILE:gRPC::grpc_cpp_plugin>` 在生成时才变成插件的真实路径；第 13 行开始的 `add_custom_command` 到构建时才调用协议编译器。所以只配置不构建时，构建目录里找不到 `hector.pb.h`。Infinity 的 `CMakeLists.txt` 第 55 行用 `execute_process` 在配置时启动编译器读取版本号，是因为下面第 57 行的 `if` 马上就要用这个版本号做判断。

下一篇是 [C++20 模块是怎样被构建出来的](modules.md)，也可以[返回分类](README.md)。
