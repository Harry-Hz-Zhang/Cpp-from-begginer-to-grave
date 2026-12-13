# 第 3 章第 4 篇　借用一段数据：视图

[回到本章目录](README.md)

上一篇的「借用」借的是一个对象。向量数据库更常见的需求是借用**一段**连续的数据，例如表里的某一行向量。这一篇讲借用一段数据的标准写法，以及它最容易出的错。

这一篇的示例提前用到了第 5 章才正式讲的 `std::vector`。现在只需要知道：`vector` 是标准库提供的可变长数组，它在堆上申请一块连续的内存来存放元素，并且负责在自己销毁时释放这块内存。

## 借一段向量时，为什么还需要长度？

假设表里有两行，每行三个坐标。按行连续存储时，内存里的六个数依次是 1、2、3、4、5、6。[第 1 篇](1-address.md)已经讲过，裸指针只能说明从哪里开始，没有说明该读几个数，所以函数总要另外接收一个长度。指针和长度分开传，就有传错的机会。

`std::span` 把起点和元素个数装在一起。它自己不存放任何元素，只是记着「别人的数据从哪里开始、有几个」。这种只看不拥有的小对象叫**视图**。看 [span.cpp](view/span.cpp)。

```cpp
std::vector<float> row{2, 4, 6};  // vector 管理一段连续存放的数。
std::span<const float> all{row};  // span 只记录从哪里开始、共有多少个元素。
auto tail = all.subspan(1);       // 从下标 1 开始，一直取到末尾。

row[2] = 9;  // 直接改原数组中的数，没有增删元素。
std::cout << tail.size() << ' ' << tail[0] << ' ' << tail[1] << '\n';
```

```text
执行完 auto tail = all.subspan(1); 之后

  栈                                      堆（由 row 拥有）
  ┌────────────────────────┐             地址 500  504  508
  │ row（vector，拥有数据） ─┼───────────▶ ┌────┬────┬────┐
  ├────────────────────────┤             │ 2  │ 4  │ 6  │
  │ all   起点 500，个数 3  ─┼───────────▶ └────┴────┴────┘
  ├────────────────────────┤                    ▲
  │ tail  起点 504，个数 2  ─┼────────────────────┘
  └────────────────────────┘
```

图的右边是堆上的三个 `float`，它们属于 `row`。左边的 `all` 和 `tail` 是两个视图，各自只有一个起点地址和一个元素个数，在本机一共占 16 个字节。`subspan(1)` 没有复制任何元素，它只是算出了一个新的起点和新的个数。

因为视图看的就是原来的数据，所以 `row[2] = 9` 之后，通过 `tail[1]` 读到的也是 9。输出是 `2 4 9`。尖括号里的 `const float` 表示不能通过这个视图修改元素。

在 [row_slice.cpp](view/row_slice.cpp) 中，`row_id` 是从 0 开始的行号，`dimension` 是每行元素个数。

```cpp
float table[]{1, 2, 3, 4, 5, 6};
std::span<const float> all{table};
constexpr std::size_t dimension{3};
std::size_t row_id{1};
// 跳过前面 row_id 行，再取一行。长度按元素个数计算。
auto row = all.subspan(row_id * dimension, dimension);
```

查找行号 1 时，先跳过 1 行，每行 3 个数，因此起点是下标 3。再读 3 个数，就得到 4、5、6。

**改一处：** 把行号改为 0，结果应为 1、2、3。

[mutable_span.cpp](view/mutable_span.cpp) 将只读的 `std::span<const float>` 换成对整数可写的 `std::span<int>`。函数按值接收的是一份视图，复制视图只复制了起点和个数，坐标仍然在同一个数组里。循环中的 `int& value` 绑定到原元素，所以中间的 4 变成 8，末尾的 6 变成 12。

**改一处：** 把循环里的 `int&` 改成 `int`，循环每次只改一个临时副本，原数组仍输出 `2 4 6`。

> 📝 **工程经验**：向量检索的全部数据都是「很多行等长的 `float`」，如果每取一行都复制一份，内存和时间都会翻倍。所以真实工程的接口统一返回视图，数据只存一份。Hector 的 `src/common/types.cppm` 里，`DenseVectorAccessor` 上方的注释写着「原始稠密向量只存一份，索引通过它读取」，它的成员函数 `Get` 返回 `std::span<const float>`，调用者借到一行只读坐标。

## 视图什么时候会失效？

视图不拥有数据，所以它和裸指针有同样的弱点：数据没了，视图不会知道。`span` 记住的那个起点地址会变成悬空的地址。

数据消失最隐蔽的一种方式是 `vector` **扩容**。`vector` 申请的那块内存大小是固定的。当你不断追加元素、把它装满以后，再追加一个，它只能申请一块更大的新内存，把所有旧元素搬过去，然后释放旧的那块。元素搬了家，之前记下的地址就全部作废。打开 [invalidate.cpp](view/invalidate.cpp)。

```cpp
std::vector<int> ids{7};
ids.shrink_to_fit();                 // 让容量尽量贴近元素个数，下一次追加就必须扩容。
const int* old_place = ids.data();   // 记下第一个元素现在的地址。
std::span<const int> view{ids};      // 视图里记的也是这个地址，外加元素个数 1。

ids.push_back(8);   // 原来那块内存已满，vector 申请更大的一块，把元素搬过去，再释放旧的。

std::cout << "moved=" << (old_place != ids.data())
          << " stale=" << (view.data() != ids.data())
          << " size=" << view.size() << '\n';
```

`data()` 返回第一个元素的地址，`push_back` 在末尾追加一个元素。输出是 `moved=1 stale=1 size=1`。

```text
执行 ids.push_back(8) 之前                 执行之后

  ids ──────▶ 地址 500 ┌───┐              ids ──────▶ 地址 800 ┌───┬───┐
  old_place ─▶         │ 7 │                                   │ 7 │ 8 │
  view ─────▶          └───┘                                   └───┴───┘
                                          old_place ─▶ 地址 500（已经释放）
                                          view ─────▶  地址 500（已经释放），个数仍是 1
```

左半边是追加之前：`ids`、`old_place`、`view` 三者记的都是地址 500。右半边是追加之后：`ids` 搬到了新地址 800，现在有两个元素；`old_place` 和 `view` 没有人通知它们，仍然记着地址 500，而那块内存已经还给了堆。三个输出各证明一件事：`moved=1` 说明元素确实搬了家，`stale=1` 说明视图还指着旧地址，`size=1` 说明视图连「现在有两个元素」都不知道。

这个示例只比较了地址，没有通过 `old_place` 或 `view` 去读数据。如果读了，就是上一篇见过的 `heap-use-after-free`。

**改一处，先猜再运行：** 在 `ids.shrink_to_fit();` 的下一行加一句 `ids.reserve(2);`，意思是提前申请好能放两个元素的内存。这时 `push_back(8)` 不需要扩容，元素不搬家，输出变成 `moved=0 stale=0 size=1`。

由此得到一条使用视图的规则：**拿到视图以后，在用完它之前，不要对原来的容器做任何可能增删元素的操作。** 回头看 [span.cpp](view/span.cpp)，它特意只写了 `row[2] = 9`，修改已有元素不会让元素搬家，所以视图一直有效。

> 📝 **工程经验**：因为失效不会报错，真实工程会把「这个视图能用多久」直接写进接口注释。Hector 的 `DenseVectorAccessor::Get`（`src/common/types.cppm`）上方写着「视图在表存活期间永远有效、内容不变」。它敢这样承诺，是因为实现它的 `DenseColumn`（`src/core/columns.cppm`）没有用一个会扩容的大数组，而是把数据分成一块一块来存。成员 `chunks_` 是记录各个块在哪里的目录，构造函数（`src/core/column_store_impl.cpp`）里的注释写着「块目录唯一一次分配；之后只写入槽位、不再重新分配」。空间不够时只增加新的块，已经写好的块永远不搬家。如果换成一个会扩容的 `vector`，它就做不出这种承诺。

## 临时对象活到哪一刻？

数据消失的另一种方式更快：有些对象只活一条语句。函数按值返回的结果如果没有被存进任何变量，它就是一个没有名字的**临时对象**。打开 [temporary.cpp](view/temporary.cpp)，`Trace` 和前面的 `Page` 一样，出生和消失时各打印一个词。

```cpp
Trace make(int id) { return Trace{id}; }

int main() {
    {
        std::cout << make(1).id << ' ';   // 临时对象活到这条语句的分号，然后立刻销毁。
        std::cout << "next ";
        const Trace& kept = make(2);      // 只读引用直接绑定临时对象时，它的寿命延长到 kept 的作用域结束。
        std::cout << "kept" << kept.id << ' ';
    }
    std::cout << "end\n";
}
```

输出是 `make1 1 gone1 next make2 kept2 gone2 end`，分两段来看。

第一段是 `make1 1 gone1 next`。`make(1)` 返回一个临时的 `Trace`，这条语句读出它的 `id` 并打印。语句在分号处结束，临时对象随即销毁，所以 `gone1` 出现在 `next` 之前。规则是：**临时对象活到它所在的那一整条语句结束。**

第二段是 `make2 kept2 gone2 end`。这次 `gone2` 没有紧跟在 `make2` 后面，而是等到了内层右花括号。原因是语言有一条特别规定：如果用一个只读引用**直接**接住临时对象，这个临时对象的寿命就延长到和引用一样长。

**改一处，先猜再运行：** 把 `const Trace& kept = make(2);` 改成 `int kept_id = make(2).id;`，下一行相应地改成打印 `kept_id`。这次临时对象没有被引用接住，它在分号处就销毁了，输出变成 `make1 1 gone1 next make2 gone2 kept2 end`。`gone2` 挪到了 `kept2` 的前面。

### 让视图去看临时对象

延长寿命的规定只对「引用直接绑定临时对象」有效，对视图无效。视图只是一个记着地址和长度的普通对象，编译器不知道它在看谁。

`std::string_view` 是专门看字符串的视图，它和 `span` 一样只记起点和长度，第 5 章会正式讲。[errors/view_dangling.cpp](errors/view_dangling.cpp) 是一个故意写错的程序。

```cpp
std::string make_name() {
    return "a row name that is long enough to live on the heap";
}

int main() {
    // make_name() 返回的临时字符串在这条语句的分号处销毁，name 只记住了它的地址和长度。
    std::string_view name = make_name();
    std::cout << name << '\n';
}
```

`std::string` 是拥有字符的字符串，它把字符放在堆上，销毁时释放。`make_name()` 返回一个临时的 `std::string`，`name` 记下了它的字符在堆上的地址。到了分号，临时字符串销毁，字符被释放，`name` 成了悬空的视图。

构建 `s03_bad_view_dangling` 时，本机编译器已经给出警告。

```text
view_dangling.cpp:12:29: warning: object backing the pointer will be destroyed at the end of the full-expression [-Wdangling-gsl]
```

这句话的意思是「视图背后的那个对象会在这条完整的语句结束时销毁」。不开检查器直接运行，本机打印出来的是一行看不见的字符（其中大多数是零字节），原来的文字不见了。带检查器运行，报告的第一行是 `ERROR: AddressSanitizer: heap-use-after-free`，往下找自己文件名所在的行，可以看到这块内存在 `view_dangling.cpp:12` 释放、在 `view_dangling.cpp:13` 被读取。

改正的办法是让一个有名字的 `std::string` 先接住返回值，再让视图去看它。

```cpp
std::string owner = make_name();   // owner 拥有这些字符，活到作用域结束。
std::string_view name = owner;     // 视图看的是 owner，owner 还在，视图就有效。
```

> 📝 **工程经验**：`string_view` 做函数的**参数**非常安全，也非常常见，因为调用期间实参一定还活着，而且不管调用方手里是 `std::string`、字面量还是另一个视图，都可以不复制地传进来。Hector 的 `src/core/api.cppm` 里，`FindColumn(std::string_view name)` 和 `ValidateName(std::string_view kind, std::string_view name)` 都是按值接收视图。危险的是把视图**存起来**，放进成员变量或者函数返回的结果里，这时必须有人保证它看的字符串活得比它久。读代码时看到视图出现在参数位置可以放心，出现在成员或返回值位置就要多想一步「它看的是谁」。

## 选读：按字节查看一段内存

这一小节第一遍可以跳过，第 9 章讲文件格式时会回到这里。

[bytes.cpp](view/bytes.cpp) 里的三个字节依次存着 65、0、66。`std::byte` 是标准库里表示「一个原始字节」的类型。字符串构造时额外传入长度 3，因此中间那个零也被复制。输出的第一项是 3，第二项是 1，说明下标 1 处仍然是零字符。这再一次说明了「起点加长度」比「只有起点」可靠：如果只给起点、靠遇到零字节来判断结束，这段数据读到第二个字节就会停下。

`reinterpret_cast<const char*>` 是第 2 章 `static_cast` 之外的另一种类型转换。它不改变任何字节，只是要求编译器把这个地址当成另一种类型的指针来用。它几乎不做检查，用错了就是未定义行为，所以只应该出现在「按字节读写原始内存」这类很底层的地方。

> 📝 **工程经验**：数据库把数据写进文件时，写的不是整数和浮点数，而是一个个字节。Hector 的存储层把「一段只读字节」统一写成 `std::span<const std::byte>`，例如 `src/storage/byte_io_impl.cpp` 里的 `StringByteWriter::WriteBytes(std::span<const std::byte> data)`，函数体只有一句 `data_.append(reinterpret_cast<const char *>(data.data()), data.size());`，用 `data.data()` 取起始地址、用 `data.size()` 取字节数，再用和 `bytes.cpp` 相同的转换把字节当成字符追加进字符串。这正是本篇反复出现的「起点加长度」。

下一篇：[进阶选读](5-advanced.md)。第一遍学习可以直接跳到[小结、练习和自测](6-summary.md)。
