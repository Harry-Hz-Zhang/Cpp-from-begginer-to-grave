# 五、为什么我跑的是一个程序，却有两项测试？

程序是可以启动的文件。一次测试还可以规定给它哪些输入、允许它运行多久、怎样才算通过。打开[第一章清单](../../01-clion/CMakeLists.txt)，看末尾几行。

```cmake
add_executable(s01_args args.cpp)
add_test(NAME s01_args COMMAND s01_args)
add_test(NAME s01_words COMMAND s01_args red "blue sky")
```

根目录的清单先写了一句 `enable_testing()`。有了它，这个目录和之后进入的子目录里的 `add_test` 才会被记下来。漏掉这一句时 `add_test` 不会报任何错，只是悄悄地不起作用。`add_test(NAME 检查名 COMMAND 程序 参数...)` 每写一条就登记一次。第一条只启动程序。第二条启动同一个程序，给它传两个参数。所以 `s01_words` 是测试名，拿去当构建目标会找不到。

启动命令的第一个词如果是项目里的可执行目标，CMake 会帮你找到实际文件。比如 [s07_options](../04-options/CMakeLists.txt) 真正运行的是 `score`。想指定从哪个目录读文件，可以在参数后加 `WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"`。省略时这里默认从登记这条测试对应的构建子目录开始。

## 从列名单到亲手验证

```bash
cmake -S . -B build/study -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/study --target s01_args three s07_check
ctest --test-dir build/study -N -R '^s01_'
ctest --test-dir build/study -R '^s01_words$' -V
ctest --test-dir build/study -R '^(three|s07_check)$' --output-on-failure
```

| 参数 | 为什么这里要用它？ |
| --- | --- |
| `--test-dir build/study` | 选这次构建产生的测试名单。终端直接调用 CTest 时，先自己编译需要的程序。 |
| `-N` | 只列出名字。上面的第三行应当列出两个名字。 |
| `-R '表达式'` | 用模式筛选**测试名**。`^s01_` 表示开头相同，`^s01_words$` 表示全名相同。最后一行的竖线表示匹配两个名字中的任意一个。单引号避免终端先处理这些符号。 |
| `-V` | 连启动命令、工作目录和正常输出一起显示。可以核对 `blue sky` 是否被算成了一个参数。 |
| `--output-on-failure` | 失败时显示程序输出，适合一起检查很多程序。加 `-j 4` 可以同时运行至多四项。 |

### 三种最常见的意外

**`No tests were found!!!`。** 这句话有两个常见原因，按下面的顺序检查。

1. 先把 `-R` 和后面的表达式一起去掉，只留 `ctest --test-dir 构建目录 -N`。如果这时能列出测试，说明是筛选表达式没有匹配上任何名字。
2. 如果去掉筛选以后仍然一项都没有，最常见的原因是**根清单忘了写 `enable_testing()`**，或者把它写在了 `add_subdirectory` 的后面。自己从头搭工程时特别容易漏掉这一行。[从零搭工程](../05-from-scratch/README.md)的第三步让你亲手制造了一次。

**`Could not find executable`。** CTest 只负责启动程序，不负责编译。看到这句话，先检查这个程序有没有在同一个构建目录里构建过。

**改了代码，测试结果却没变。** 同样因为 CTest 不负责编译。改完源文件要先执行 `cmake --build`，再执行 `ctest`，否则运行的还是上一次编出来的旧程序。

> 📝 **工程经验**：筛选表达式写错时，`ctest` 打印 `No tests were found!!!` 以后仍然以成功退出，自动化流程会把它当成「测试通过」。加上 `--no-tests=error` 可以让这种情况变成失败。Hector 的 `README.md` 第 47 行在带 `-R` 的测试命令后面加了这个参数。课程里可以这样试：`ctest --test-dir build/study -R nothing --no-tests=error`，再用 `echo $?` 查看退出码，本机是 8。

## 三种常见的检查标准

**第一种让程序自己报告成败。** [distance_test.cpp](../02-library/tests/distance_test.cpp) 检查两个条件，都满足时返回 0，否则返回 1。`s07_check` 没有附加输出规则，正常退出时 CTest 默认用这个返回值判断。

**第二种检查打印的内容。** `set_tests_properties(测试名... PROPERTIES 属性名 值 ...)` 给已登记的测试设置要求。请对照第一章原文。

```cmake
set_tests_properties(three PROPERTIES PASS_REGULAR_EXPRESSION "^3\n$")
```

这条规则用正则表达式，也就是一小段描述文字长相的规则。仅写 `3` 时，`13` 里也能找到它。`^` 要求从开头读，接着必须有一个 3。CMake 将双引号中的 `\n` 变成换行，`$` 要求到这里就结束。多打一行文字也会失败。

再读两种常见的写法。`"^25 *\n$"` 中星号只管紧挨着它的空格，允许零个或多个空格。`[0-9]+` 允许一个或多个数字，所以计时练习可以接受不同的耗时。要匹配字面上的加号，可以写 `[+]`。想让正则引擎收到一个反斜杠，CMake 的双引号里通常需要写两个反斜杠。

这里有个容易忽略的区别。设置 [PASS_REGULAR_EXPRESSION](https://cmake.org/cmake/help/latest/prop_test/PASS_REGULAR_EXPRESSION.html) 后，CTest 会按匹配结果判定，普通退出码会被忽略。超时、崩溃等仍可能让测试失败。所以「输出通过」本身不能证明程序还返回了 0。

**第三种限制时间。** `set_tests_properties(s11_rpc PROPERTIES TIMEOUT 15)` 给第十一章的一次通信留出 15 秒。超过这个时间，CTest 会结束这项测试并记录失败。

**第四种规定「不许出现什么」。** 属性 `FAIL_REGULAR_EXPRESSION` 和第二种正好相反：只要输出里出现了匹配的文字，测试就算失败。读 Hector 的 `tests/build/CMakeLists.txt` 时会遇到它。第 35 到 38 行登记的测试会故意用错误的参数重新配置整个工程，它同时设置了两条规则：`PASS_REGULAR_EXPRESSION` 要求输出里出现预期的报错文字，`FAIL_REGULAR_EXPRESSION "Configuring done"` 要求输出里不能出现「配置完成」。两条合起来才能证明「配置确实失败了，而且是因为预期的原因失败的」。

同一处还有一个属性 `LABELS configure`。它给测试贴上一个标签，之后可以用 `ctest -L configure` 只运行带这个标签的测试。测试很多时，标签比正则表达式更适合用来分组。

## 为什么 Hector 还能列出很多更细的测试名？

第 11 章用的是 `add_test(NAME s11_unit COMMAND s11_unit)`。这样 CTest 只登记一项，程序里面有几个 GoogleTest 用例，CTest 并不知道。

另一种做法是让 CMake 替你把每个用例都登记成一项。[从零搭工程](../05-from-scratch/tests/CMakeLists.txt)的测试清单里有这两行。

```cmake
include(GoogleTest)
gtest_discover_tests(shape_gtest)
```

`include(GoogleTest)` 读入 CMake 自带的一个模块，`gtest_discover_tests` 这条命令就来自它，所以两行缺一不可。它的工作方式是：构建结束以后启动一次测试程序，让程序报出自己有哪些用例，再为每个用例各登记一项测试。从零搭工程的第四步里，`ctest` 列出的 `Area.Rectangle` 和 `Area.ZeroWidth` 就是这样来的。这样做的好处是可以用 `-R` 单独运行某一个用例，失败时在列表里直接看到是哪一项。

> 📝 **工程经验**：用例多了以后，一个测试程序里可能有几百个用例。只登记一项时，一个用例失败，整个程序就显示失败，还得去翻输出才知道是谁。Hector 的 `tests/CMakeLists.txt` 第 1 行是 `include(GoogleTest)`，第 21 到 22 行对两个测试程序分别调用 `gtest_discover_tests`，所以它的 `ctest -N` 能列出每一个用例的名字。

想用鼠标完成相同操作，可以看[CLion 的测试窗口](../../01-clion/workshop.md)。接下来读[怎样引入包](packages.md)，或[返回分类](README.md)。
