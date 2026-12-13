# 十三、命令行速查表

这一篇把前面各篇用过的命令行参数集中到一处，按「你正在做什么」分成六类。每个参数都配了一条可以在本机直接执行的例子。

所有例子都在课程根目录执行。它们用的是[从零搭工程](../05-from-scratch/README.md)的成品目录，因为它小，几秒钟就能跑完。构建目录统一放在 `build/sheet` 下面，试完可以整个删除。

## 一、配置：让 CMake 读清单并写出构建规则

| 参数 | 含义 | 本机可以执行的例子 |
| --- | --- | --- |
| `-S <目录>` | 源目录，也就是根清单所在的目录。 | `cmake -S 07-build/05-from-scratch -B build/sheet -G Ninja` |
| `-B <目录>` | 构建目录，不存在时会自动创建。 | 同上一行。 |
| `-G <生成器>` | 为哪种构建工具写规则。省略时用平台默认值，本机的默认值是 `Unix Makefiles`，不是 Ninja。 | 同上一行。 |
| `-D名字=值` | 往这个构建目录的缓存里写一个变量，可以写多次。 | `cmake -S 07-build/05-from-scratch -B build/sheet -DCMAKE_BUILD_TYPE=Release` |
| `--preset <名字>` | 使用预设文件里的一组配置。要在预设文件所在的目录执行。 | `(cd 07-build/04-options && cmake --preset plain)` |
| `--list-presets` | 列出预设文件里有哪些配置预设。 | `cmake -S 07-build/04-options --list-presets` |
| `--fresh` | 先丢掉这个构建目录原有的缓存，再重新配置。 | `cmake --fresh -S 07-build/05-from-scratch -B build/sheet -G Ninja` |

已经配置过的目录再次配置时，`-G` 可以省略，因为生成器记在缓存里。`-S` 省略时 CMake 会把当前所在的目录当作源目录，所以在课程根目录给一个子工程重新配置时，仍然要写 `-S`。读老文档时还会见到先进入构建目录、再执行 `cmake ..` 的写法，两个点表示上一级目录，这种写法把当前目录当作构建目录，把上一级目录当作源目录。

## 二、构建：让构建工具照着规则干活

| 参数 | 含义 | 本机可以执行的例子 |
| --- | --- | --- |
| `--build <构建目录>` | 调用这个目录对应的构建工具。 | `cmake --build build/sheet` |
| `--target <目标...>` | 只构建指定的目标和它依赖的东西。可以缩写成 `-t`。 | `cmake --build build/sheet --target shape_app` |
| `--parallel <数量>` | 最多同时执行几个任务。可以缩写成 `-j`。 | `cmake --build build/sheet --parallel 4` |
| `--verbose` | 显示每一条真实的编译和链接命令。可以缩写成 `-v`。 | `cmake --build build/sheet --clean-first --verbose` |
| `--clean-first` | 先删除已有的构建产物再构建，缓存保留。 | 同上一行。 |
| `--config <类型>` | 只对多配置生成器有用，例如 Xcode。Ninja 的构建类型在配置时就定了，不用这个参数。 | 本机使用 Ninja，没有可以练习的例子。 |
| `--target help` | 让 Ninja 列出这个目录里可以请求的全部目标。 | `cmake --build build/sheet --target help` |

`--verbose` 只显示这一次真正执行的命令。如果目标已经是最新的，屏幕上只有 `ninja: no work to do.`，这时配上 `--clean-first`，或者先改动一下源文件，就能看到命令了。

## 三、查看：不改任何东西，只看现在的状态

| 参数 | 含义 | 本机可以执行的例子 |
| --- | --- | --- |
| `-N` | 只读取缓存，不重新配置。通常和 `-L` 一起用。 | `cmake -N -L build/sheet` |
| `-L` | 列出缓存里的变量。加 `A` 包括高级变量，加 `H` 附带说明文字。 | `cmake -N -LAH build/sheet` |
| `--help-command <命令>` | 显示一条清单命令的完整文档。 | `cmake --help-command add_library` |
| `--help-variable <变量>` | 显示一个变量的文档。 | `cmake --help-variable CMAKE_BUILD_TYPE` |
| `--help-property <属性>` | 显示一个属性的文档。 | `cmake --help-property INTERFACE_LINK_LIBRARIES` |
| `--graphviz=<文件>` | 配置的同时把目标之间的依赖关系写成一份图描述文件。 | `cmake -S 07-build/05-from-scratch -B build/sheet --graphviz=build/sheet/deps.dot` |

最后一条执行完以后，用 `grep -- '->' build/sheet/deps.dot` 能看到 `shape_app -> shape` 和 `shape_check -> shape` 两条依赖。

## 四、排查：清单的行为和你想的不一样时

| 参数 | 含义 | 本机可以执行的例子 |
| --- | --- | --- |
| `--trace` | 配置时逐行打印 CMake 执行过的每一条命令。输出很长。 | `cmake -S 07-build/05-from-scratch -B build/sheet --trace-source=CMakeLists.txt` |
| `--trace-expand` | 和 `--trace` 相同，但是把变量都换成实际的值。 | `cmake -S 07-build/05-from-scratch -B build/sheet --trace-expand --trace-source=CMakeLists.txt` |
| `--trace-source=<文件>` | 只跟踪指定的文件，可以大幅减少输出。 | 见上面两行。 |
| `--debug-find` | 配置时打印每一次查找包、库、程序的全过程。输出非常长，这个例子在本机有七百多行。 | `cmake -S 07-build/08-library-kinds -B build/sheet-find -G Ninja --debug-find` |
| `--debug-find-pkg=<包名>` | 只打印指定包的查找过程。 | 见表格下面的说明。 |

`--debug-find-pkg` 要用在真的调用了 `find_package` 的工程上。课程的远程调用练习会查找 Protobuf，可以这样看它的查找过程，前提是本机已经安装了那三个包。

```bash
cmake -S . -B build/sheet-rpc -G Ninja -DLEARN_RPC=ON --debug-find-pkg=Protobuf
```

输出会列出 CMake 尝试过的每一个路径，最后一段是 `The file was found at` 加上实际选中的包配置文件。怎样读这份输出，见[包和生成代码](packages.md)。

## 五、脚本和小工具：不需要工程也能用

| 参数 | 含义 | 本机可以执行的例子 |
| --- | --- | --- |
| `-P <脚本>` | 把一个文件当作脚本直接执行，不生成任何构建规则。 | `cmake -P 07-build/cmake/list.cmake` |
| `-D名字=值` 配合 `-P` | 给脚本传变量。`-D` 必须写在 `-P` 的前面。 | `cmake -DCMAKE_MESSAGE_LOG_LEVEL=WARNING -P 07-build/cmake/list.cmake` |
| `-E <工具>` | 调用 CMake 自带的跨平台小工具，例如复制文件、创建目录、打印文字。 | `cmake -E echo "hello from cmake"` |
| `-E make_directory` | 创建目录，上级目录不存在时一并创建。 | `cmake -E make_directory build/sheet/tmp/deep` |
| `-E copy` | 复制文件。 | `cmake -E copy 07-build/01-pair/square.h build/sheet/tmp/` |
| `--install <构建目录>` | 按清单里的 `install` 规则，把产物复制到安装目录。 | `cmake --install build/sheet --prefix build/sheet/installed` |

第二行的例子执行后什么都不打印。脚本里的输出都是 `STATUS` 级别，而传入的变量要求只显示警告及以上级别的消息。把这个 `-D` 挪到 `-P` 的后面再执行，三行输出又回来了，因为写在 `-P` 后面的 `-D` 不会生效。

清单里的 `"${CMAKE_COMMAND}" -E copy ...` 用的就是 `-E`。这样写的好处是不依赖系统自带的 `cp` 命令，换到 Windows 也能用。

## 六、测试：ctest 的常用参数

下面的例子要求 `build/sheet` 已经构建过。

| 参数 | 含义 | 本机可以执行的例子 |
| --- | --- | --- |
| `--test-dir <构建目录>` | 指定去哪个构建目录找测试名单。 | `ctest --test-dir build/sheet` |
| `-N` | 只列出测试名，不运行。 | `ctest --test-dir build/sheet -N` |
| `-R <表达式>` | 只运行名字匹配的测试。 | `ctest --test-dir build/sheet -R '^shape_app$'` |
| `-E <表达式>` | 排除名字匹配的测试。 | `ctest --test-dir build/sheet -E app` |
| `-V` | 显示每项测试的启动命令和全部输出。 | `ctest --test-dir build/sheet -V` |
| `--output-on-failure` | 只在失败时显示那一项的输出。 | `ctest --test-dir build/sheet --output-on-failure` |
| `-j <数量>` | 同时运行多项测试。 | `ctest --test-dir build/sheet -j 4` |
| `--rerun-failed` | 只重新运行上一次失败的测试。 | `ctest --test-dir build/sheet --rerun-failed` |
| `--no-tests=error` | 一项测试都没有匹配到时，让 `ctest` 以失败退出。 | `ctest --test-dir build/sheet -R nothing --no-tests=error` |
| `-L <标签>` | 只运行带有指定标签的测试，标签由测试属性 `LABELS` 设置。 | 课程的测试没有设置标签，Hector 的用法见[测试和输出](tests.md)。 |
| `-C <类型>` | 只对多配置生成器有用，和 `--config` 配套。 | 本机使用 Ninja，没有可以练习的例子。 |
| `--preset <名字>` | 使用预设文件里的测试预设。 | `(cd 07-build/04-options && ctest --preset detail)`，要先按[终端参数](terminal.md)一篇配置并构建过 `detail`。 |

> 📝 **工程经验**：自动化流程里运行 `ctest` 时最好带上 `--no-tests=error`。不带它时，筛选表达式写错导致一项测试都没跑，`ctest` 仍然以成功退出，流程会误以为测试全部通过。Hector 的 `README.md` 第 47 行给出的测试命令是 `ctest --preset debug -R 'DistanceKernelTest|MetricTest' --no-tests=error`，在筛选表达式后面特意加上这个参数，原因就在这里。

[返回分类](README.md) · [回到第 7 章](../README.md)
