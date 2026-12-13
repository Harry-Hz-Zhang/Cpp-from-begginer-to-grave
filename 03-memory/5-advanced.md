# 第 3 章第 5 篇　进阶选读

[回到本章目录](README.md)

**这一篇第一遍学习可以整篇跳过。** 这里的三个话题在日常业务代码里很少出现，但在 Hector 和 Infinity 的底层模块里都能见到。等你读源码时遇到 `alignas`、`new (地址)`、`mmap` 这几个写法，再回来看对应的小节即可。

## 对齐：对象的起始地址有什么要求？

第 4 章的 [layout.cpp](../04-classes/data/layout.cpp) 会讲到，编译器要求每种类型的对象从特定倍数的地址开始，这叫**对齐**。例如 `float` 要从 4 的倍数的地址开始。`alignof(类型)` 可以查询这个倍数，`alignas(倍数)` 可以要求编译器使用更大的倍数。打开 [align.cpp](advanced/align.cpp)。

```cpp
struct Plain {
    float values[4];
};

// alignas(64) 要求每个 Wide 对象的起始地址都是 64 的倍数。
struct alignas(64) Wide {
    float values[4];
};

int main() {
    Wide wide{};
    auto address = reinterpret_cast<std::uintptr_t>(&wide);   // 把地址当作整数来做取余。
    std::cout << alignof(Plain) << ' ' << sizeof(Plain) << ' '
              << alignof(Wide) << ' ' << sizeof(Wide) << ' '
              << (address % 64 == 0) << '\n';
}
```

本机输出是 `4 16 64 64 1`。五个数依次说明：`Plain` 按 4 字节对齐，占 16 字节；`Wide` 按 64 字节对齐，占 64 字节；`wide` 这个对象的地址确实是 64 的倍数。两个结构体的成员完全相同，`Wide` 却占了 64 字节，因为对象的大小必须是对齐倍数的整数倍，编译器在四个 `float` 后面补了 48 个字节的空位。`std::uintptr_t` 是一种足够放下一个地址的无符号整数类型。

为什么有人愿意多占空间来换对齐？处理器有一类能一次计算 4 个、8 个甚至 16 个 `float` 的批量指令，其中一些要求或者偏好数据从 16、32、64 的倍数的地址开始。

> 📝 **工程经验**：Infinity 用批量指令算向量距离时，需要把一组 8 个中间结果一次性存到一个小数组里，这个小数组就用 `alignas` 对齐。`src/common/simd/hnsw_simd_func.cppm` 的 `F32CosAVX` 函数开头有三行 `alignas(64) float MulTmpRes[8];` 这样的声明，后面用 `_mm256_store_ps(MulTmpRes, mul);` 把结果写进去。`_mm256_store_ps` 这条指令要求目标地址是 32 的倍数，地址不满足要求时程序会直接崩溃，所以数组必须先对齐。这种写法只出现在最底层的计算函数里，在快照里搜索 `alignas(`，整个 Infinity 的 `src` 目录只有十几处。

## 定位构造：在已有的内存上构造对象

[第 2 篇](2-lifetime.md)讲过，`new` 做两件事：分配空间，执行构造函数。有时候空间已经有了，只想做后一件事。例如一个内存池一次向系统要了很大一块内存，之后要在这块内存的不同位置上陆续构造很多小对象。

C++ 为此提供了一种特殊的写法，叫**定位构造**，英文名是 placement new：在 `new` 后面加一对圆括号，里面写一个地址，意思是「不要分配，就在这个地址上构造」。打开 [placement.cpp](advanced/placement.cpp)。

```cpp
int main() {
    // room 是栈上的一块字节数组，大小和对齐都按 Page 的要求准备。此时还没有 Page 对象。
    alignas(Page) unsigned char room[sizeof(Page)];
    std::cout << "room ";

    Page* page = new (room) Page{3};   // 圆括号里给出地址：不分配内存，只在这里执行构造函数。
    std::cout << "use" << page->id << ' ';

    page->~Page();   // 这块内存不是 new 分配的，所以不能 delete，只能手动执行析构函数。
    std::cout << "end\n";
}
```

输出是 `room open3 use3 close3 end`。`room` 先打印出来，这时内存已经准备好，但 `open3` 还没有出现，说明「有空间」的时候还没有对象。`new (room) Page{3}` 执行以后 `open3` 才出现。

| 刚执行完哪一行？ | `room` 这块内存 | 上面有 `Page` 对象吗？ |
| --- | --- | --- |
| `alignas(Page) unsigned char room[sizeof(Page)];` | 已经存在，在栈上，共 4 个字节。 | 没有，只是一些字节。 |
| `Page* page = new (room) Page{3};` | 还是这块内存，没有新的分配。 | 有了，`id` 是 3。 |
| `page->~Page();` | 还在，要到 `main` 结束才随栈帧消失。 | 没有了，析构函数已经执行。 |

`delete` 也做两件事：执行析构函数，释放空间。这里空间是栈上的数组，不归我们释放，所以只能做前一半，写法就是直接调用析构函数 `page->~Page()`。这是全课程唯一一处需要手动调用析构函数的地方。

> 📝 **工程经验**：Infinity 的内存块管理就是「先要一大块，再在上面构造」。`src/common/memory/memory_chunk_impl.cpp` 里先用 `new char[alloc_size]` 申请一整块原始字节，下一步写 `next_chunk = new (allocated_chunk) ChainedMemoryChunk(alloc_size);`，在这块字节的开头构造一个记录块信息的对象，块里剩下的空间留给后面的数据。这样做的原因是向系统申请内存比较慢，一次多要一些、自己切着用，比每次要一小块快得多。你平时用的 `std::vector` 内部也是这个思路：`reserve` 只要空间，`push_back` 再在空间上构造元素。

## 内存映射：把文件当成一段内存

读文件的普通办法是：自己准备一个数组，请操作系统把文件内容复制进来。文件有几个 G 时，这次复制又慢又占内存。

操作系统提供了另一种办法，叫**内存映射**，对应的系统调用是 `mmap`。它不复制文件，而是在程序的地址空间里划出一段地址，并且承诺「你读这段地址的哪一部分，我就把文件的哪一部分给你」。程序拿到一个起始地址，之后像读普通数组一样读它。打开 [map_file.cpp](advanced/map_file.cpp)。

```cpp
char path[] = "/tmp/s03_map_XXXXXX";
int fd = mkstemp(path);   // 创建并打开一个临时文件，fd 是操作系统给它的编号。
write(fd, "rows", 4);

// 请操作系统把文件的前 4 个字节映射成一段只读内存，返回这段内存的起始地址。
void* start = mmap(nullptr, 4, PROT_READ, MAP_PRIVATE, fd, 0);
std::string_view text(static_cast<const char*>(start), 4);   // 视图只借用这段内存。
std::cout << text << '\n';

munmap(start, 4);   // 映射也是资源，用完要解除。
close(fd);
unlink(path);       // 删除临时文件。
```

输出是 `rows`。这几个函数来自操作系统而不是 C++ 标准库，所以头文件是 `<sys/mman.h>` 和 `<unistd.h>`，它们只在 macOS 和 Linux 上存在，本章的 [CMakeLists.txt](CMakeLists.txt) 因此把这个目标包在了 `if(UNIX)` 里面。`mmap` 的六个参数依次是：希望映射到哪个地址（写 `nullptr` 表示由系统决定）、映射多少字节、要什么权限（这里是只读）、映射方式、哪个文件、从文件的第几个字节开始。为了突出主线，示例没有检查这些调用是否成功，真实代码必须检查。

把本章的知识串起来看这段代码：`mmap` 返回的 `void*` 是[第 1 篇](1-address.md)选读里那种没有类型的地址；`string_view` 是[第 4 篇](4-view.md)的视图，它不拥有这段内存；`munmap` 之后视图就悬空了；而「用完必须 `munmap`」正是[第 3 篇](3-owner.md)说的资源，可以交给带自定义删除器的独占指针。

> 📝 **工程经验**：Hector 读快照文件时就是把这三样东西合在一起用的。`src/storage/file_wal_impl.cpp` 的 `ReadSnapshot` 函数先调用 `::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0)`，参数的形状和上面的示例一样；紧接着定义一个调用 `::munmap(data, size)` 的删除器 `unmap`，再用 `std::unique_ptr<void, decltype(unmap)> mapping(ptr, unmap);` 把这段映射交给独占指针；然后用 `std::string_view data(static_cast<const char *>(ptr), size);` 做出一个覆盖整个文件的视图去解析。函数上方的注释写着「映射只在校验与重建期间有效」，说的就是这个视图的有效期。映射的好处是程序不必自己准备一个和文件一样大的数组，文件的哪一部分被读到，操作系统才把哪一部分调入内存。

下一篇：[读真实工程、小结、练习和自测](6-summary.md)