# 第 5 章第 5 篇　文件、目录与计时

程序结束以后，内存里的数据就没有了。想让数据留下来，必须写进文件。这一篇讲标准库里读写文件的工具，为第 9 章讲存储做准备，顺带介绍操作目录和测量耗时的工具。

## 怎样把文字写进文件，再读回来？

第 2 章用 `std::cout` 往屏幕上写，用 `std::cin` 从键盘读。读写文件用的是同一套写法，只是把屏幕和键盘换成了文件。打开 [text_file.cpp](files/text_file.cpp)，运行 `s05_text_file`。

```cpp
const auto path = std::filesystem::temp_directory_path() / "s05_text_file.txt";
{
    std::ofstream out(path);          // 打开文件用于写入。
    out << "rows 3\n" << "name cat\n";
}                                     // out 在这里销毁，文件随之关闭。

std::ifstream in(path);               // 打开同一个文件用于读取。
if (!in) {                            // 打开失败时，流对象当作条件使用会得到假。
    std::cout << "cannot open\n";
    return 1;
}
std::string key;
int rows{};
in >> key >> rows;                    // 用法和 std::cin 完全一样。
std::string line;
std::getline(in, line);               // 读走第一行末尾剩下的换行。
std::getline(in, line);               // 读到完整的第二行。
std::cout << key << '=' << rows << " [" << line << "]\n";
```

预期输出是 `rows=3 [name cat]`。示例的最后两句关闭文件并删除它，这里没有贴出来。

`std::ofstream` 是输出文件流，名字里的 o 代表输出，f 代表文件。创建它的时候给出路径，文件就被打开了。文件不存在时会新建，已经存在时原来的内容会被清空。之后对它用 `<<`，内容就写进文件。`std::ifstream` 是输入文件流，对它用 `>>` 和 `std::getline`，用法和 `std::cin` 完全相同。两者都在头文件 `<fstream>` 里。

这段代码有三处值得细看。

**第一，写入的部分被一对花括号包了起来。** `out` 是花括号里的局部变量，执行到右花括号时它被销毁，它的析构函数负责把还没写出去的内容写完，并且关闭文件。这就是第 4 章讲过的「让对象在析构时自动归还资源」的写法，你不需要自己记着调用 `close()`。如果不关闭就去读同一个文件，可能读不到刚写的内容，因为内容还停留在内存的缓冲区里。

**第二，打开以后要检查是否成功。** 文件可能不存在，也可能没有读取权限。`if (!in)` 检查的就是这件事：流对象可以直接当条件用，一切正常时为真，出过错时为假。

**第三，`>>` 之后接 `getline` 要多读一次。** 这是第 2 章讲 `std::cin` 时提过的坑。`in >> key >> rows` 读完 `3` 就停住了，第一行末尾的换行还留在那里。第一次 `getline` 读到的是这个换行之前的空内容，第二次才读到 `name cat`。

**改一处，先猜结果，再运行。** 删掉第一句 `std::getline(in, line);`。输出变成 `rows=3 []`，方括号里是空的。再做第二个实验：把 `std::ifstream in(path);` 改成 `std::ifstream in(path / "nope");`，让它去打开一个不存在的文件。输出变成 `cannot open`。

> 📝 **工程经验**：文字格式的好处是人能直接打开看，所以配置文件和测试报告常用它；坏处是读的时候要逐字符解析，慢，而且浮点数转成文字再转回来可能有细微的误差。数据库真正存数据的文件都用下一节的二进制格式。Hector 只在评测工具里写文字文件，`bench/hector_eval.cpp` 用 `std::ofstream csv(path, std::ios::app | std::ios::ate);` 把每次评测的结果追加到一个表格文件的末尾。第二个实参里的 `std::ios::app` 表示「追加，不要清空原有内容」，多个选项用按位或 `|` 组合。

## 怎样把内存里的数原样写进文件？

一个 `float` 在内存里占 4 个字节。把这 4 个字节原封不动地写进文件，读的时候再原封不动地放回内存，就得到了完全相同的数。这叫**二进制读写**，它不经过文字，所以又快又不丢精度。打开 [binary_file.cpp](files/binary_file.cpp)，运行 `s05_binary_file`。

```cpp
std::vector<float> vector{1.5f, 2.5f, 4.0f};
{
    std::ofstream out(path, std::ios::binary);   // 二进制模式。
    out.write(reinterpret_cast<const char*>(vector.data()), vector.size() * sizeof(float));
}
std::cout << std::filesystem::file_size(path) << ' ';

std::vector<float> loaded(3);                    // 先准备好能装下 3 个 float 的空间。
std::ifstream in(path, std::ios::binary);
in.read(reinterpret_cast<char*>(loaded.data()), loaded.size() * sizeof(float));
std::cout << in.gcount() << ' ' << loaded[2] << '\n';
```

预期输出是 `12 12 4`。

```text
内存里的 vector：  [ 1.5 ][ 2.5 ][ 4.0 ]      每个方括号是 4 个字节，一共 12 个字节
                     │      │      │
                     ▼      ▼      ▼         write 把这 12 个字节原样写出去
文件里的内容：     [4 字节][4 字节][4 字节]    文件大小是 12 个字节
```

图的上半部分是内存，下半部分是文件，中间的箭头表示字节被原样复制，没有经过任何转换。

`std::ios::binary` 让流以二进制模式打开文件，写进去的字节不做任何改动。`out.write(起点, 字节数)` 从给定的地址开始，把指定个数的字节写进文件。它不关心这些字节原来是什么类型。

`vector.data()` 返回指向第一个元素的指针，类型是 `float*`。`write` 要的是指向字节的指针 `const char*`，所以要用[第 2 章第 1 篇](../02-syntax/1-values.md)讲过的 `reinterpret_cast` 告诉编译器「请把这段 `float` 的内存当成一串字节来看」。字节数是元素个数乘以每个元素的大小，3 乘 4 等于 12。

读取是反过来的过程。`in.read(起点, 字节数)` 把文件里的字节原样放进给定的内存。**内存必须事先准备好。** `std::vector<float> loaded(3);` 创建了一个已经有 3 个元素的数组，`read` 才有地方放数据。`in.gcount()` 报告上一次实际读到了多少个字节。

**改一处，先猜结果，再运行。** 把要写的数组改成四个数 `{1.5f, 2.5f, 4.0f, 8.0f}`，读取的部分不动。输出变成 `16 12 4`：文件有 16 个字节，但是程序只读了 12 个，第四个数留在文件里没有读。这说明二进制文件本身不记录「里面有几个数、每个数是什么类型」，读的一方必须事先知道格式。真实的文件格式会在开头先写一个文件头，说明后面有多少条数据、每条多长。

二进制读写有两条限制要记住。第一，只有像 `int`、`float` 这样「内容就是全部」的简单类型才能这样整块读写。`std::string` 和 `std::vector` 的对象里存的是指向另一块内存的指针，把指针的数值写进文件毫无意义。第二，不同的机器保存多字节整数的字节顺序可能不同，第 2 章的 `casts.cpp` 让你看到过这一点，第 9 章会讲怎样写出与机器无关的文件格式。

> 📝 **工程经验**：向量数据的评测集通常是几百万条向量的二进制文件，加载时的做法是先看文件多大，再把数据直接读进最终要用的容器，中间不经过任何临时缓冲。Hector 的评测工具（`bench/eval_io_impl.cpp`）里是 `std::ifstream file(path, std::ios::binary | std::ios::ate);`，`std::ios::ate` 让文件一打开就定位到末尾，紧接着的 `file.tellg()` 报告当前位置，也就是文件的总长度，然后 `file.seekg(0)` 回到开头，再用 `file.read(reinterpret_cast<char *>(&dim), sizeof(dim))` 读出第一个整数。读完以后它立刻检查 `!file.read(...)`，读取失败就返回一个「数据损坏」的错误。数据库对文件里的每一个字节都不能想当然。

## 创建目录、拼路径、列出文件

前两个示例已经用到了 `std::filesystem`。它是 C++17 加入标准库的一组工具，专门处理路径、目录和文件属性。打开 [directory.cpp](files/directory.cpp)，运行 `s05_directory`。

```cpp
namespace fs = std::filesystem;   // 给很长的命名空间起一个短名字。

const fs::path dir = fs::temp_directory_path() / "s05_directory_demo";
std::error_code ec;                              // 出错的原因会写进这个变量。
fs::remove_all(dir, ec);                         // 先清掉上一次运行可能留下的内容。

fs::create_directories(dir / "segments", ec);    // 中间缺的目录会一起建好。
std::cout << (ec ? "failed" : "created") << ' ';

std::ofstream(dir / "segments" / "wal-1.log") << "x";
int logs = 0;
for (const auto& entry : fs::directory_iterator(dir / "segments", ec)) {
    if (entry.path().extension() == ".log") ++logs;
}
std::cout << logs << ' ' << fs::exists(dir / "missing") << ' ';

fs::remove_all(dir, ec);
std::cout << fs::exists(dir) << '\n';
```

预期输出是 `created 1 0 0`。

`fs::path` 是表示路径的类型。两个路径之间的 `/` 不是除法，而是这个类型专门定义的「拼接路径」运算，它会自动处理中间的分隔符。这又是一个「同一个符号、不同类型、不同含义」的例子。`fs::temp_directory_path()` 返回系统的临时目录，练习程序把文件放在那里，就不会弄脏项目目录。

| 函数 | 做什么？ |
| --- | --- |
| `fs::create_directories(路径)` | 创建目录，中间缺少的各级目录一起创建。 |
| `fs::exists(路径)` | 这个路径存在吗？ |
| `fs::file_size(路径)` | 文件有多少个字节？ |
| `fs::directory_iterator(路径)` | 配合范围循环，逐个给出目录里的每一项。 |
| `路径.extension()` | 取出扩展名，例如 `.log`。 |
| `fs::remove(路径)` | 删除一个文件。 |
| `fs::remove_all(路径)` | 删除目录以及里面的全部内容。 |

这些函数大多有两种形式。不带 `std::error_code` 参数的形式在出错时抛出异常。带这个参数的形式不抛异常，而是把出错原因写进这个变量，调用者用 `if (ec)` 检查。示例用的是后一种。

> 📝 **工程经验**：数据库的启动代码大量使用带 `std::error_code` 的那一种形式，因为「目录已经存在」「文件不存在」在启动时都是正常情况，要当场判断并且转成自己的错误信息，用异常反而绕远。Hector 的 `Engine::Open`（`src/core/engine_impl.cpp`）开头就是 `std::error_code ec;`、`std::filesystem::create_directories(dir, ec);`、`if (ec) { return absl::ErrnoToStatus(...); }` 三句，下一句的 `dir / kLockFileName` 用斜杠拼出锁文件的路径。它列出日志目录时用的是 `fs::directory_iterator it(dir, ec);`（`src/storage/file_wal_impl.cpp`）。`remove_all` 会不加确认地删除整个目录树，传给它的路径一定要是程序自己创建的。

## 怎样量出一段代码运行了多久？

打开 [elapsed.cpp](files/elapsed.cpp)，运行 `s05_elapsed`。

```cpp
using Clock = std::chrono::steady_clock;   // 只会往前走的时钟，适合量时间差。
const auto start = Clock::now();           // 记下开始的时刻。
std::this_thread::sleep_for(std::chrono::milliseconds(20));   // 用睡眠代替耗时的工作。
const auto elapsed = Clock::now() - start; // 两个时刻相减得到一段时长。
const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
std::cout << "at least 20ms: " << (ms >= 20) << '\n';
```

预期输出是 `at least 20ms: 1`。

`<chrono>` 头文件里有三个概念。**时钟**能告诉你现在的时刻。**时刻**是时钟上的一个点。**时长**是两个时刻之间的距离。`Clock::now()` 返回一个时刻，两个时刻相减得到一个时长。`duration_cast<单位>(时长)` 把时长换算成指定的单位，`.count()` 取出里面的数字。

示例没有直接打印毫秒数，因为每次运行的实际耗时都略有不同，可能是 20，也可能是 23，自动测试无法核对一个会变的数。所以它只打印「是否不少于 20 毫秒」。

量时间差要用 `steady_clock`，不要用 `system_clock`。后者是「墙上的钟」，会因为系统自动校时而突然跳动，算出来的时间差可能是负数。

> 📝 **工程经验**：性能评测的第一步就是给 `steady_clock` 起一个短名字。Hector 的评测工具（`bench/hector_eval.cpp`）开头是 `using Clock = std::chrono::steady_clock;`，和这个示例的第一行相同。只量一次是不可靠的，因为操作系统随时可能把处理器让给别的程序。真实的评测会把同一段代码重复执行很多次，再看中位数和最慢的那百分之一，[第 11 章](../11-frameworks/README.md)讲性能测试时会展开。

## 一句话带过：把可调用对象存起来

这一章用过三种「可以加圆括号调用的东西」：第 2 章的函数指针、本章的函数对象和 lambda。有时需要一个变量或者形参，能装下其中任何一种。标准库为此提供了 `std::function`。写成 `std::function<bool(int)>` 时，尖括号里的 `bool(int)` 表示「接收一个 `int`、返回 `bool`」，凡是符合这个形状的可调用对象都能放进去。

它的完整示例在[第 6 章第 2 篇](../06-generic/2-advanced.md)的 `callback.cpp`，那里还会比较它和「把可调用对象当作模板参数」两种做法的差别。现在只要能认出它就够了。Hector 的位图类（`src/common/bitmap.cppm`）有一个成员函数 `void ForEachSet(const std::function<void(size_t)> &fn) const;`，意思是「对每一个为 1 的位，调用一次你给我的 `fn`，并把位置传给它」。

下一篇请读[读真实工程、小结、练习和自测](6-summary.md)。
