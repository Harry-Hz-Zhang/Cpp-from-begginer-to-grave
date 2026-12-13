# 第 3 章第 3 篇　谁负责释放：三种智能指针

[回到本章目录](README.md)

上一篇留下了一个难题：堆上的对象必须有人记得 `delete`，而且只能 `delete` 一次。忘了就是泄漏，多了就是重复释放，早了就是悬空指针。靠人记是靠不住的。

上一篇也给出了解决问题的线索：栈上的对象离开作用域时，析构函数会**自动**执行。那么只要做一个栈上的小对象，让它保存堆上对象的地址，并且在自己的析构函数里写上 `delete`，释放这件事就不用人记了。标准库已经把这种小对象做好了，它们统称**智能指针**，放在头文件 `<memory>` 里。

**拥有**一个对象，意思是负责在合适的时候释放它。这个责任叫**所有权**。三种智能指针对应三种所有权安排。

## 独占指针：只有一个主人

打开 [unique_object.cpp](owner/unique_object.cpp)，`Page` 仍然是上一篇那个出生和消失时各打印一行的类型。

```cpp
int main() {
    {
        // make_unique 同样是先分配、再构造，然后把地址交给 owner 保管。
        std::unique_ptr<Page> owner = std::make_unique<Page>(2);
        std::cout << "use" << owner->id << ' ';
    }   // owner 自己是栈上的局部对象。它在这里销毁，它的析构函数替我们执行 delete。
    std::cout << "end\n";
}
```

`std::unique_ptr<Page>` 读成「独占一个 `Page` 的指针」，尖括号里写它管理的类型。`std::make_unique<Page>(2)` 做的事情和 `new Page{2}` 一样，先在堆上分配空间，再执行构造函数，区别是它把得到的地址直接装进一个独占指针再交给你。`owner->id` 的用法和裸指针完全相同。

输出是 `open2 use2 close2 end`。整个程序里没有 `delete`，`close2` 却出现了。

```text
刚执行完 std::unique_ptr<Page> owner = std::make_unique<Page>(2); 的时刻

  栈（main 的内层花括号）             堆
  ┌──────────────────────┐          ┌───────────────┐
  │ owner                │          │ Page 对象      │
  │   内部只有一个指针 ───┼────────▶ │   id = 2      │
  └──────────────────────┘          └───────────────┘
  owner 拥有右边的对象。
  owner 自己销毁时，它的析构函数对内部的指针执行 delete。
```

图的左边是栈上的 `owner`，它是一个对象，里面只有一个裸指针，在本机它和裸指针一样占 8 个字节。右边是堆上的 `Page`。与上一篇那张图相比，画面几乎一样，唯一的区别是左边的东西从「什么都不管的裸指针」换成了「销毁时会执行 `delete` 的对象」。

| 刚执行完哪一行？ | 栈上有什么？ | 堆上有什么？ | 谁负责释放堆上的对象？ |
| --- | --- | --- | --- |
| `... owner = std::make_unique<Page>(2);` | 对象 `owner`，里面有一个指针。 | 一个 `Page`，`id` 为 2。 | `owner`。 |
| `std::cout << "use" ...` | 同上。 | 同上。 | `owner`。 |
| 内层右花括号 | `owner` 已销毁。 | `Page` 已经析构，空间已归还。 | `owner` 的析构函数刚刚完成了这件事。 |

**改一处，先猜再运行：** 去掉内层的一对花括号。输出变成两行，第一行是 `open2 use2 end`，第二行是 `close2`，因为 `owner` 要到 `main` 结束才销毁。你能预测 `close2` 的位置，就说明已经理解了「自动释放」是在哪一行发生的。

> 📝 **工程经验**：真实工程里，独占指针最常见的位置是类的成员：一个对象拥有另一个较大的对象，自己销毁时顺带把它释放。Hector 的 `FlatIndex`（`src/index/index.cppm`）有一个成员 `std::unique_ptr<Int8Codes> codes_;`，表示「这个索引独自拥有一份量化编码」。这样写的好处是析构函数里不用手写任何 `delete`：`src/index/flat_index_impl.cpp` 里它的析构函数只有一行 `FlatIndex::~FlatIndex() = default;`，意思是让编译器按默认规则生成。编译器生成的版本会在销毁索引时自动销毁每个成员，`codes_` 再把编码释放掉。第 4 章会把这个好处叫作「零法则」。

### 独占指针不能复制，只能转交

既然只有一个主人，独占指针就不允许复制。否则两个独占指针保存同一个地址，它们销毁时会对同一个对象各执行一次 `delete`。看 [unique.cpp](owner/unique.cpp)，这个例子管理的是一个整数。

```cpp
auto original = std::make_unique<int>(7);  // 返回独占这个整数的智能指针。
auto owner = std::move(original);          // owner 接过所有权。
std::cout << "empty=" << (original == nullptr) << " row=" << *owner << '\n';
```

输出是 `empty=1 row=7`。`std::move(original)` 的意思是「我同意把 `original` 手里的东西交出去」。交接完成后，`owner` 保存着整数的地址，`original` 里面的指针被改成了空。假设整数在堆上的地址是 500。

| 刚执行完哪一行？ | `original` 里的指针 | `owner` 里的指针 | 堆上的整数 | 谁负责释放？ |
| --- | --- | --- | --- | --- |
| `auto original = std::make_unique<int>(7);` | 500 | `owner` 还不存在。 | 在地址 500，值是 7。 | `original` |
| `auto owner = std::move(original);` | 空 | 500 | 仍在地址 500，没有搬动。 | `owner` |
| `main` 结束 | 已销毁。它是空的，什么也不做。 | 已销毁。它执行了 `delete`。 | 已归还。 | 已完成。 |

注意第二行：堆上的整数一个字节都没有动，变的只是「谁记着它的地址」。把指针改成空这件事具体是哪段代码做的，第 4 章讲到[移动构造函数](../04-classes/2-lifetime.md)时你会亲手写一遍，这里先记住现象。

**改一处：** 去掉 `std::move`，写成 `auto owner = original;`。编译器会拒绝复制独占指针，本机报错的第一行是 `error: call to implicitly-deleted copy constructor of 'unique_ptr<int>'`。报错里的 `copy constructor` 指的是「用一个已有对象复制出新对象」的那个函数，第 4 章会讲；`deleted` 表示这个函数被禁用了。

## 从函数签名读出所有权

读真实工程时，最常用的一项技能是只看函数的形参类型，就判断出这个函数是**借用**对象，还是**接管**对象。

先看借用。[borrow.cpp](owner/borrow.cpp) 中的函数只想读一下整数。

```cpp
void print(const int* row) {
    std::cout << *row << ' ';   // 只借用这个整数。
}

int main() {
    auto owner = std::make_unique<int>(7);
    print(owner.get());         // get() 取出地址，owner 继续持有对象。
    std::cout << *owner << '\n';
}
```

`owner.get()` 只是向独占指针索取当前地址，所有权没有变。函数返回后，`owner` 仍然能读取整数 7，所以输出是 `7 7`。

再看 [sink.cpp](owner/sink.cpp)，它把借用和接管放在了一起。

```cpp
// 形参是裸指针：函数只在调用期间看一眼，不负责释放。
void peek(const Page* page) { std::cout << "peek" << page->id << ' '; }

// 形参按值接收独占指针：调用方必须用 std::move 把所有权交进来。
void consume(std::unique_ptr<Page> page) {
    std::cout << "consume" << page->id << ' ';
}   // 形参 page 在这里销毁，它管理的 Page 随之析构。

int main() {
    auto owner = std::make_unique<Page>(7);
    peek(owner.get());
    std::cout << "still=" << (owner != nullptr) << ' ';
    consume(std::move(owner));
    std::cout << "still=" << (owner != nullptr) << '\n';
}
```

输出是 `open7 peek7 still=1 consume7 close7 still=0`。调用 `peek` 之后 `owner` 还拥有对象，所以 `still=1`。调用 `consume` 时，所有权从 `main` 的 `owner` 转交给了形参 `page`。函数返回时形参销毁，`Page` 也跟着析构，所以 `close7` 出现在第二个 `still` 之前，而且这时 `main` 里的 `owner` 已经是空的。

| 形参写法 | 含义 | 调用方怎样传？ | 调用之后，调用方还拥有对象吗？ |
| --- | --- | --- | --- |
| `const Page* page` | 借用，对象可以不存在。 | `owner.get()` | 仍然拥有。 |
| `const Page& page` | 借用，对象一定存在。 | `*owner` | 仍然拥有。 |
| `std::unique_ptr<Page> page` | 接管。 | `std::move(owner)` | 不再拥有，`owner` 变空。 |
| `const std::unique_ptr<Page>& page` | 借用，但是要求调用方必须用独占指针保管对象。比较少见。 | `owner` | 仍然拥有。 |

**改一处：** 把 `consume(std::move(owner));` 改成 `consume(owner);`。编译器同样会报 `call to implicitly-deleted copy constructor`，因为按值传参需要复制，而独占指针不能复制。这条报错在提醒你：所有权转移必须由调用方明确写出 `std::move`，它不会悄悄发生。

> 📝 **工程经验**：按值接收 `unique_ptr` 是「这个对象以后归我」最清楚的写法，因为调用的地方必须出现 `std::move`，读代码的人一眼就能看到所有权在哪里换了手。Infinity 的 `PhysicalOperator`（`src/executor/physical_operator.cppm`）的构造函数接收 `std::unique_ptr<PhysicalOperator> left` 和 `right` 两个参数，初始化列表里再写 `left_(std::move(left)), right_(std::move(right))`，意思是「左右两个子算子交给我，由我负责到底」。形参已经是独占指针了，为什么存进成员时还要再写一次 `std::move`，第 4 章的[右值引用一节](../04-classes/2-lifetime.md#rvalue)会解释。

## 独占指针也能管理内存以外的资源

到这里你可能以为智能指针只能管 `new` 出来的内存。其实需要「用完必须归还」的东西还有很多：打开的文件要关闭，上了的锁要解开，向操作系统借的内存映射要解除。这些东西统称**资源**。

C 语言风格的文件接口用 `std::FILE*` 表示一个打开的文件，用完必须调用 `std::fclose` 关闭，忘了关就是文件泄漏。独占指针允许我们告诉它「销毁时不要执行 `delete`，改为调用我指定的函数」，这个指定的函数叫**自定义删除器**。打开 [deleter.cpp](owner/deleter.cpp)。

```cpp
// 自定义删除器：独占指针销毁时不执行 delete，而是调用这个函数。
void close_file(std::FILE* file) {
    std::cout << "closing ";
    std::fclose(file);
}

int main() {
    {
        // 尖括号里的第二项是删除器的类型，圆括号里的第二项是删除器本身。
        std::unique_ptr<std::FILE, void (*)(std::FILE*)> file(std::tmpfile(), close_file);
        std::fputs("row", file.get());   // get() 借出裸指针给 C 函数使用。
        std::cout << "written ";
    }   // file 离开作用域，close_file 被自动调用。
    std::cout << "done\n";
}
```

这段代码里长的只有声明那一行，拆开来读。

- `std::tmpfile()` 创建并打开一个临时文件，返回 `std::FILE*`。程序结束后系统会自动删除这个临时文件，所以示例不会在你的磁盘上留下东西。
- `std::unique_ptr<std::FILE, void (*)(std::FILE*)>` 的尖括号里有两项。第一项 `std::FILE` 是被管理的类型。第二项 `void (*)(std::FILE*)` 是删除器的类型，按[第 1 篇讲函数指针](1-address.md)的方法读，它是「指向一个接收 `std::FILE*`、没有返回值的函数的指针」。
- 圆括号里也有两项：要管理的地址，以及删除器 `close_file`。

输出是 `written closing done`。`closing` 出现在 `done` 之前，说明文件是在内层右花括号处被自动关闭的。

**改一处，先猜再运行：** 去掉内层的一对花括号。输出会变成两行，`written done` 在第一行，`closing` 在第二行。

> 📝 **工程经验**：Hector 写快照文件时就是这么做的。`src/storage/file_wal_impl.cpp` 里有一行 `using FileHandle = std::unique_ptr<std::FILE, decltype(&std::fclose)>;`，其中 `decltype(&std::fclose)` 是在问编译器「`fclose` 这个函数的指针是什么类型」，省得手写。接着 `WriteSnapshot` 函数用 `FileHandle file(std::fopen(path.c_str(), "wb"), &std::fclose);` 打开文件。打开文件之后，这个函数里有五处 `HECTOR_RETURN_IF_ERROR`，每一处都可能让函数提前返回。如果靠手写 `fclose`，每个出口都要写一遍，漏一个就泄漏一个文件；交给独占指针以后一个都不用写。函数末尾还有一句 `std::fclose(file.release())`：`release()` 让独占指针交出地址并且不再负责它，因为这里要亲手关闭文件并检查关闭是否成功。

## 共享指针：最后一个主人离开时才释放

有时候一个对象确实有好几个使用者，而且说不清谁最后用完。例如一张表正在被三个查询同时读取，哪个查询最后结束是运行时才知道的。这时让任何一方独占都不合适。

共享指针 `std::shared_ptr` 的办法是**数人头**：它记录当前有几个共享指针在持有同一个对象，这个数字叫**引用计数**。每多一个持有者计数加 1，每少一个减 1，减到 0 的那一刻才释放对象。先看 [shared.cpp](owner/shared.cpp)，它管理一个整数，只观察计数。

```cpp
auto table = std::make_shared<int>(7);
std::cout << table.use_count() << ' ';
{
    auto reader = table;  // 两个智能指针持有同一个整数。
    std::cout << reader.use_count() << ' ';
}                         // reader 在这里销毁，table 仍然持有这个整数。
std::cout << table.use_count() << '\n';
```

`use_count()` 返回当前的计数，输出是 `1 2 1`。与独占指针不同，共享指针可以直接复制，`auto reader = table;` 不需要 `std::move`。

**改一处：** 把 `auto reader = table;` 改为 `auto& reader = table;`。这次只是给 `table` 多起了一个名字，没有产生新的共享指针，输出就从 `1 2 1` 变成 `1 1 1`。判断一段代码会不会让计数变化，要看它有没有创建新的共享指针对象。

这个例子看不到释放。[shared_object.cpp](owner/shared_object.cpp) 把整数换成了会打印的 `Page`。

```cpp
{
    auto table = std::make_shared<Page>(7);
    std::cout << table.use_count() << ' ';
    {
        auto reader = table;   // 只复制了共享指针，Page 仍然只有一个。
        std::cout << reader.use_count() << ' ';
    }   // reader 销毁，计数从 2 减到 1，Page 还不能析构。
    std::cout << table.use_count() << ' ';
}   // 最后一个持有者 table 销毁，计数减到 0，Page 在这里析构。
std::cout << "end\n";
```

输出是 `open7 1 2 1 close7 end`。`open7` 只出现一次，说明复制共享指针没有复制 `Page`。`close7` 出现在计数回到 1 之后、`end` 之前，说明 `reader` 销毁时对象没有被释放，直到 `table` 也销毁才释放。

### 计数存在哪里？

`table` 和 `reader` 是两个独立的变量，它们怎么都能看到同一个计数？答案是计数不存在任何一个共享指针里面，它和对象一样放在堆上，这块记录叫**控制块**。

```text
内层花括号里，刚执行完 auto reader = table; 的时刻

  栈                                 堆
  ┌─────────────────────┐
  │ table               │          ┌────────────────────┐
  │   指向对象的指针 ────┼────┬───▶ │ Page 对象  id = 7  │
  │   指向控制块的指针 ──┼──┐ │     └────────────────────┘
  ├─────────────────────┤  │ │
  │ reader              │  │ │     ┌────────────────────┐
  │   指向对象的指针 ────┼──┼─┘  ┌▶ │ 控制块             │
  │   指向控制块的指针 ──┼──┴────┘  │   共享持有者数 = 2  │
  └─────────────────────┘          └────────────────────┘
```

图的左边是栈上的两个共享指针。每个共享指针里有两个裸指针，所以在本机它占 16 个字节，是独占指针的两倍。两个共享指针的第一个指针都指向同一个 `Page`，第二个指针都指向同一个控制块。复制共享指针时，新指针抄走这两个地址，再顺着第二个地址去把控制块里的数字加 1。共享指针销毁时，顺着地址去把数字减 1，如果减完是 0，就析构 `Page`。

`std::make_shared<Page>(7)` 会一次申请一块足够大的内存，把对象和控制块放在一起，所以它比先 `new` 一个对象、再交给共享指针要少申请一次内存。这是优先使用 `make_shared` 的原因。

共享指针比独占指针贵：它多占一个指针的空间，多一块控制块，每次复制和销毁都要去改计数，而且为了让多个线程可以同时持有，改计数用的是比普通加减更慢的原子操作（第 8 章会讲）。所以能用独占指针解决的地方，不要用共享指针。

### 共享指针作为参数和返回值

Infinity 的函数签名里到处是 `shared_ptr`，而且有按值和按只读引用两种写法。打开 [shared_param.cpp](owner/shared_param.cpp)。

```cpp
// 工厂函数按值返回共享指针，调用方成为第一个持有者。
std::shared_ptr<Page> open_page(int id) { return std::make_shared<Page>(id); }

// 按值接收：形参是一个新的共享指针，调用期间多一个持有者。
void by_value(std::shared_ptr<Page> page) { std::cout << page.use_count() << ' '; }

// 按只读引用接收：形参只是调用方那个共享指针的另一个名字，计数不变。
void by_reference(const std::shared_ptr<Page>& page) { std::cout << page.use_count() << ' '; }

int main() {
    {
        auto table = open_page(7);
        by_value(table);
        by_reference(table);
    }
    std::cout << "end\n";
}
```

输出是 `open7 2 1 close7 end`。在 `by_value` 里面，计数是 2，因为形参 `page` 是从 `table` 复制出来的一个新共享指针，函数返回时它销毁，计数回到 1。在 `by_reference` 里面，计数是 1，因为形参只是 `table` 的别名，没有产生新的共享指针。

| 写法 | 含义 | 什么时候用？ |
| --- | --- | --- |
| `const std::shared_ptr<Page>& page` | 借用调用方的共享指针，不动计数。这里的 `const` 限制的是共享指针本身，表示函数不会让它改指别处。 | 函数只在调用期间使用对象。 |
| `std::shared_ptr<Page> page` | 函数自己也成为一个持有者。 | 函数要把对象存起来，在调用结束以后继续使用。 |
| 返回类型是 `std::shared_ptr<Page>` | 把一份持有权交给调用方。 | 工厂函数，或者把成员分享出去。 |

**改一处，先猜再运行：** 把 `by_value(table);` 改成 `by_value(std::move(table));`。这次 `table` 把自己的持有权转交给了形参，没有产生新的持有者，所以函数里打印的计数是 1。函数返回时形参销毁，计数变成 0，`Page` 当场析构。之后 `table` 已经是空的，`by_reference` 打印 0。完整输出是 `open7 1 close7 0 end`。

> 📝 **工程经验**：按值传递共享指针每次都要原子地加一次、减一次计数，在调用非常频繁的路径上这笔开销看得见，所以只是「用一下」的函数都按只读引用接收。Infinity 的 `PhysicalOperator`（`src/executor/physical_operator.cppm`）里有一个成员函数 `const std::shared_ptr<DataTable> &output() const { return output_; }`，它把成员按只读引用交出去，调用方如果只是读一下，就不会改动计数；调用方如果想长期持有，自己再复制一份。同一个文件里 `GetOutputTypes` 的返回类型是 `std::shared_ptr<std::vector<std::shared_ptr<DataType>>>`，从里往外读：一个个共享的 `DataType`，装在一个 `vector` 里，这个 `vector` 本身也是共享的。

## 两个对象互相持有：循环引用

共享指针有一个著名的陷阱。[errors/cycle.cpp](errors/cycle.cpp) 是一个故意写错的程序，运行目标是 `s03_bad_cycle`。

```cpp
struct Node {
    int id;
    std::shared_ptr<Node> next;   // 持有另一个节点，会让对方的计数加 1。
    explicit Node(int n) : id(n) {}
    ~Node() { std::cout << "free" << id << ' '; }
};

int main() {
    {
        auto a = std::make_shared<Node>(1);
        auto b = std::make_shared<Node>(2);
        a->next = b;
        b->next = a;   // 两个节点互相持有对方。
        std::cout << a.use_count() << ' ' << b.use_count() << ' ';
    }   // 局部变量 a 和 b 销毁，两个计数各减到 1，谁也降不到 0。
    std::cout << "end\n";
}
```

用上一篇的方法构建并运行它，本机输出是 `2 2 end`。两个 `free` 都没有出现，两个节点都泄漏了。

```text
内层花括号结束以后（局部变量 a 和 b 已经销毁）

  堆
  ┌──────────────────┐  next   ┌──────────────────┐
  │ 节点 1           │ ──────▶ │ 节点 2           │
  │ 持有者数 = 1     │ ◀────── │ 持有者数 = 1     │
  └──────────────────┘  next   └──────────────────┘
  栈上已经没有任何指针指向它们，但两个节点互相把对方的计数撑在 1。
```

图里只剩堆上的两个节点。节点 1 的成员 `next` 持有节点 2，节点 2 的成员 `next` 持有节点 1。要让节点 1 的计数降到 0，需要节点 2 先销毁；要让节点 2 销毁，又需要节点 1 先销毁。两边互相等，谁也走不了。这叫**循环引用**。

这个泄漏很隐蔽。本机用 `leaks --atExit` 检查这个程序，它报告的是 `0 leaks for 0 total leaked bytes`，没有查出来。工具没有报告，不等于没有泄漏，这个例子里能证明泄漏的只有那两个没出现的 `free`。

解决办法是让其中一个方向**不算人头**。弱指针 `std::weak_ptr` 能记住一个被共享指针管理的对象在哪里，但它不让计数加 1。[cycle_fixed.cpp](owner/cycle_fixed.cpp) 与上面只差一行。

```cpp
std::weak_ptr<Node> next;   // 弱指针只记住对方在哪里，不让对方的计数加 1。
```

输出变成 `1 1 free2 free1 end`。两个计数都是 1，只有栈上的 `a` 和 `b` 算作持有者。内层花括号结束时，后创建的 `b` 先销毁，节点 2 的计数降到 0，打印 `free2`；随后 `a` 销毁，打印 `free1`。

**改一处：** 把 `cycle_fixed.cpp` 里的 `std::weak_ptr` 改回 `std::shared_ptr`，输出变回 `2 2 end`。

### 弱指针怎样使用它观察的对象？

弱指针不拥有对象，所以对象随时可能已经没了。它不允许直接解引用，使用前必须先问一句「对象还在吗」。看 [weak.cpp](owner/weak.cpp)。

```cpp
std::weak_ptr<int> observer;
{
    auto table = std::make_shared<int>(7);
    observer = table;
    auto reader = observer.lock();  // 此时对象还在，lock 返回一个共享所有者。
    std::cout << *reader << ' ';
}   // reader 和 table 依次销毁，observer 不会留住那个整数。
std::cout << "expired=" << observer.expired() << '\n';
```

`lock()` 的意思是「如果对象还活着，就给我一个共享指针，在我用完之前别让它消失」。对象还在时，它返回一个有效的共享指针，计数临时加 1；对象已经销毁时，它返回空的共享指针。`expired()` 直接回答对象是不是已经没了。输出是 `7 expired=1`。

> 📝 **工程经验**：弱指针在真实工程里最常见的用途，是把「自己」交给一个稍后才执行的任务。Infinity 的 `MemoryIndexer::Commit`（`src/storage/invertedindex/memory_indexer_impl.cpp`）往线程池里放任务时，捕获的是 `weak_ptr = weak_from_this()`，任务真正执行时先写 `if (const auto shared_ptr = weak_ptr.lock(); shared_ptr)`，拿到了才继续干活。这样做是因为任务可能排队很久，如果任务持有的是共享指针，索引对象就会被队列里的任务一直撑着不能释放；用弱指针，索引可以正常销毁，任务轮到时发现对象没了，就什么都不做。

## 四种关系，四种写法

把这一篇的内容收成一张表。读代码时看到一个指针或引用，先判断它属于哪一行。

| 关系 | 含义 | 典型写法 | 对象什么时候释放？ |
| --- | --- | --- | --- |
| 独占拥有 | 只有我负责释放。 | `std::unique_ptr<T>` | 这个独占指针销毁时。 |
| 共享拥有 | 我们几个共同负责，最后离开的释放。 | `std::shared_ptr<T>` | 最后一个共享指针销毁时。 |
| 借用 | 我只是用一下，保证不比主人活得久。 | `T&`、`const T&`、`T*`、`const T*` | 与我无关。 |
| 观察 | 我想知道它还在不在，但不阻止它释放。 | `std::weak_ptr<T>` | 与我无关，使用前用 `lock()` 确认。 |

> 📝 **工程经验**：裸指针在现代 C++ 工程里并没有消失，它的含义变成了「借用」。约定是：裸指针和引用永远不负责释放，负责释放的一定是某个智能指针或容器。Hector 的 `FlatIndex`（`src/index/index.cppm`）把这两种成员并排放在一起：`const DenseVectorAccessor *accessor_;` 是借来的，构造函数上方的注释写着「调用方保证 accessor 比索引活得久」；`std::unique_ptr<Int8Codes> codes_;` 是自己拥有的。借用关系没有任何语法来保证安全，只能像这样靠注释写清楚谁必须比谁活得久。

下一篇：[借用一段数据：视图](4-view.md)

