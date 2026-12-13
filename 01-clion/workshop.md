# 在 CLion 里加一个程序，修一个错误，再跑一次测试

你想在第一章里加一个小计算器，让它打印 3。电脑上已经有一个能跑的 `main.cpp`，新文件也要写 `main`。怎样让两个程序各跑各的？

**先选一条路线，做完之前都用同一个名字。** 截图记录的是我第一次创建 `three` 的过程。现在这个程序已经留在工程里了。

| 今天想练什么？ | 从哪里开始？ | 要选哪个程序和测试？ |
| --- | --- | --- |
| 我想自己新建文件。 | 从第 1 步开始，创建 `three_try.cpp`。 | 运行和测试都选 `three_try`。 |
| 我想直接练编译和测试。 | 打开现成的 [three.cpp](three.cpp)，跳到第 4 步。 | 运行和测试都选 `three`。 |

## 1. 先选新文件要放在哪一层

按 `⌘1` 展开「项目」，点一下 `01-clion` 文件夹。点项目栏顶部的加号，或右键点文件夹选「新建」，再选「C/C++ 源文件」。如果光标仍在右边的编辑区里，先点左边的文件夹，避免新文件建到上一次打开的子目录里。

![项目栏上方的加号展开后，菜单里有 C/C++ 源文件](images/file-menu.jpg)

「名称」里输入 `three_try`，类型选 `.cpp`。看一下图里的「添加到目标」。**目标就是你想让构建工具做出来的东西。** 这里默认选中的长名字属于根目录那个程序。那个程序已经有自己的 `main` 了。

![新建窗口默认选中总工程的程序，下面能看到它已有的 main.cpp](images/source-form.jpg)

这次把「添加到目标」的勾去掉，也不用创建关联头文件。另一个场景才需要保留这个勾。比如给 `s07_pair` 新增一个只定义函数的 `cube.cpp`，打算让原来的 `main` 调用它，就选 `s07_pair`，让 CLion 把这个文件放进它的源文件列表。

![取消勾选后，目标一栏变灰](images/source-alone.jpg)

确认「名称」里写的是 `three_try`，点右下角的「确定」。左边的 `01-clion` 下面应该多出一个 `three_try.cpp`。

## 2. 留下一个小错误，等会儿看编译器怎么说

把 `three_try.cpp` 里的内容全部换成下面这段代码，保留第 2 行的空行，等会儿就能对上报错的行号。第 5 行末尾故意少了分号。

```cpp
#include <iostream>

// 先把两个整数相加，再把结果打印出来。
int main() {
    int total = 1 + 2
    std::cout << total << '\n';
}
```

`int total` 给一个整数起名叫 `total`。等号右边先算出 3，再把 3 存进这个整数。下一行读出它，打印一个数字，再换行。这里的 `'\n'` 表示一个换行字符。

![编辑器顶部提示此文件还没有加入目标，代码中也少了一个分号](images/outside-target.jpg)

此时出现「此文件不属于任何项目目标」很合理。文件已经存在了，CMake 还没有收到编译它的指令。**补上分号也解决不了这个提示。**

## 3. 给新程序起名，让 CLion 知道怎么构建它

按 `⌘⇧O`，输入 `01-clion/CMakeLists.txt`。看准路径，避开 `first_run` 子目录里的同名文件。在末尾加入下面三行。成品里的 `three` 已经登记好了，无需重复加。

```cmake
add_executable(three_try three_try.cpp)
add_test(NAME three_try COMMAND three_try)
set_tests_properties(three_try PROPERTIES PASS_REGULAR_EXPRESSION "^3\n$")
```

第一行创建一个程序，左边是名字，右边是源文件。第二行给 CTest 登记一次检查。`NAME` 后面是这次检查的名字，`COMMAND` 后面是它要运行的程序。两者可以不同。第三行写出检查标准，输出从头到尾只能是一个 3 加一个换行。根目录已经调用了 `enable_testing()`。

保存后，在底部打开「CMake」工具窗口，点击「重新加载 CMake 项目」。找不到按钮时，连续按两下 Shift，搜索「重新加载 CMake 项目」。看到 `Configuring done` 和 `Generating done` 就可以找新目标了。此时编译器还没有检查第 5 行。

![重新加载后，底部显示配置和生成已完成，编辑区保留着三条命令](images/registered.jpg)

## 4. 看懂错误里的两个数字

如果你刚建好 `three_try.cpp`，第 5 行已经少了分号。点右上角的目标下拉框，输入完整的 `three_try`，选中它。

如果你直接从这一步开始，先在 [three.cpp](three.cpp) 第 5 行删掉末尾的分号，再像图中一样选 `three`。

![输入 three 后，列表会缩小到相符的目标](images/pick-three.jpg)

点目标名旁边的绿色三角。底部「构建」出现一大段文字。先找带有自己文件名和 `error:` 的第一行。自己建文件时，这里应当显示 `three_try.cpp`。最后的 `ninja: build stopped` 只是在告诉你构建停了。

![编译器说声明末尾缺少分号，下面有指向行尾的记号](images/diagnostic.jpg)

```text
01-clion/three.cpp:5:22: error: expected ';' at end of declaration
```

`5:22` 表示第 5 行第 22 列。这里正好是数字 2 后面。点构建窗口里的「下一个错误」，或者双击这条诊断。下图里光标回到了出错的行。编辑器顶部的提示有时还没刷新，先核对底部实际编译的文件路径和右上角的目标。

![跳到出错的行后，右下角可以核对 5:22](images/goto-error.jpg)

把这一行修成 `int total = 1 + 2;`，再运行。同一条命令这次先完成构建，才会打开「运行」窗口。第一行路径告诉你刚刚启动了哪个文件。中间的 `3` 是程序写出来的。最后的退出代码 0 表示程序报告自己正常结束。

![程序打印 3，随后正常退出](images/three-run.jpg)

## 5. 正常结束就说明算对了吗？

打开[第一章的清单](CMakeLists.txt)，找到和你刚才运行的程序同名的测试。

* 如果刚才运行的是 `three_try`，找到你在末尾添加的 `add_test(NAME three_try COMMAND three_try)`。
* 如果刚才运行的是 `three`，找到图中第 10 行的 `add_test(NAME three COMMAND three)`。可以按 `⌘L` 输入 `10` 再回车。

![add_test 左边可以单独启动测试](images/gutter-test.jpg)

点这行左边的图标选运行，或把光标留在这行按 `⌃⇧R`。如果先看到几百条构建进度，先等它结束。这是编译、链接等工作的计数。运行了几项测试要看下一张图。

![第一次启动测试时，底部先显示构建进度](images/test-state.jpg)

![结果树显示 three 和一项测试通过，右边是 CTest 日志](images/ctest-three.jpg)

回到刚才修好分号的那个文件，把加法改成 `1 + 3`。从 `main` 旁边运行，程序会打印 4，退出代码还是 0。再从对应的 `add_test` 那一行运行，原来的检查要求输出 3，所以它会失败。

如果你改的是 `three_try.cpp`，测试窗口里却显示 `three` 通过了，那是因为你检查了另一个程序。回到清单，选自己加的 `three_try` 那一行再试。看到失败后，把算式恢复成 `1 + 2`，再跑同一项测试，确认它重新通过。

想知道 `^`、`$` 和反斜杠各管什么，可以看[输出检查的写法](../07-build/cmake/tests.md)。如果想知道 CLion 怎么找到另一个文件中的函数，接着读[跨文件调试](debugging.md)。
