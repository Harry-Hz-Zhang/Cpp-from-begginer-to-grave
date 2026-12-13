# 第 9 章第 4 篇　断电以后怎样把数据找回来

[回到本章目录](README.md)

这一篇回答本章开头的问题：把分数从 4 改成 6，程序关掉再打开，凭什么还记得 6？答案分两半。前一半是思路：先把「要做什么修改」记在一份只追加的日志里，再去改数据。后一半是实现：怎样保证日志里的字节真的到了磁盘上，以及断电时只写了半条记录该怎么办。前一半用四个不碰磁盘的小例子讲清，后一半要真的写文件。

## 先看思路：日志、检查点和重放

内存里的数据改得快，但进程一退出就没了。把整份数据每改一次就完整写一遍磁盘又太慢。数据库的办法是：每次修改只往一个文件的末尾追加一小条记录，写明「把什么改成了什么」，这个文件叫**日志**。追加很快，而且只要日志在，就能把修改重做一遍。规则是**先记日志，后改数据**，所以这种安排叫**预写日志**，英文缩写是 WAL。

| 按顺序运行这三个例子 | 程序输出 | 这一次发生了什么？ |
| --- | --- | --- |
| [s09_wal](recovery/wal.cpp) | `log=6 page=4` | 第 2 条修改已经记进日志，数据本身还是旧的 4。这时进程退出也不怕，日志里有新值 6。 |
| [s09_checkpoint](recovery/checkpoint.cpp) | `page=6 through=2` | 数据已经更新成 6，并且记下「这份数据包含了前 2 条修改」。这样一份「数据加进度」叫**检查点**。 |
| [s09_replay](recovery/replay.cpp) | `replayed=1 value=9` | 第 3 条修改又把值改成 9。重启时从检查点出发，只需要重做第 3 条，这个过程叫**重放**。 |

重放的代码只有一个循环。

```cpp
int value = 6;               // 检查点里的数据。
constexpr int through = 2;   // 检查点已经包含了前 2 条修改。
const Entry log[]{{1, 4}, {2, 6}, {3, 9}};

int replayed = 0;
for (const Entry& entry : log) {
    if (entry.number > through) {   // 序号不超过进度的修改已经在数据里了，跳过。
        value = entry.value;
        ++replayed;
    }
}
```

每条日志有一个从 1 开始、每次加一的编号，叫**日志序号**，英文缩写是 LSN。检查点记下的进度就是一个日志序号。

**改一处，先猜再运行：** 把 `value` 改成 4，`through` 改成 1，相当于手里只有更早的一份检查点。程序重放了两条修改，输出 `replayed=2 value=9`，最终的值不变。这就是记录进度的用途：检查点新一点，重放就少一点，结果都一样。

既然重放日志就能得到结果，为什么还要检查点？在这个只有一个分数的例子里确实不需要。换成一张有很多行的表，日志会越来越长，每次启动都从第 1 条重放要等很久。有了检查点，早于它的日志就可以删掉。

需要说明一点：数据库教材讲预写日志时，常说「把修改过的数据页写回磁盘」，数据页指一块固定大小的数据。Hector 和 Infinity 都不是按页写回的。它们的数据在内存里只追加，每隔一段时间把整份状态保存一次，Hector 把这份保存叫**快照**（`FileWal::SaveSnapshot`）。名字不同，作用和这里的检查点相同。

### 让重放真的读一次文件

[log_file.cpp](recovery/log_file.cpp) 把三条记录写进一个临时文件，再从文件头读回来。每行第一个数是日志序号，第二个数是新分数。

```text
1 4
2 6
3 9
```

`std::fscanf(log, "%d %d", &number, &value)` 按「两个十进制整数」的格式取数，函数要把结果写回两个变量，所以传入它们的地址。条件里的 `== 2` 表示这次成功读到了两个整数。运行 `s09_log_file`，输出 `apply=3 value=9`。

到这里思路已经完整了。但这四个例子回避了三个问题，学生最常问的也是这三个。

1. 程序调用了写函数，数据是不是已经在磁盘上了？
2. 写到一半断电，重启以后怎么知道最后一条记录是坏的？
3. 文字格式的日志，一条记录到哪里结束、有没有被改坏，怎么判断？

下面依次解决。

## 一条日志记录的逐字节布局

文字日志靠换行分隔记录，没法发现「这一行被改坏了一个字符」。真实的日志用二进制，并且在每条记录前面加一个**记录头**。打开 [record.cpp](recovery/record.cpp)。

```cpp
// 这条记录的意思是「第 2 条修改：把分数改成 6」。内容只有 1 个字节。
const std::string payload{static_cast<char>(6)};
std::string record;
put(record, payload.size(), 4);     // 第 0 至 3 字节：内容有多长。
put(record, 2, 8);                  // 第 4 至 11 字节：日志序号。
put(record, checksum(payload), 4);  // 第 12 至 15 字节：校验和。
record += payload;                  // 第 16 字节起：内容本身。
```

`put(out, value, size)` 是上一篇 `encode.cpp` 的推广：把一个整数的低 `size` 个字节按小端序追加到字符串末尾。这里用 `std::string` 当作「一串字节」的容器，它并不要求里面是文字。运行 `s09_record`，输出如下。

```text
size=17
bytes: 01 00 00 00 02 00 00 00 00 00 00 00 06 00 00 00 06
```

| 记录内的字节位置 | 字节（十六进制） | 字段 | 含义 |
| --- | --- | --- | --- |
| 0 至 3 | `01 00 00 00` | 内容长度 | 内容有 1 个字节。读的人靠它知道这条记录到哪里结束。 |
| 4 至 11 | `02 00 00 00 00 00 00 00` | 日志序号 | 这是第 2 条修改。 |
| 12 至 15 | `06 00 00 00` | 校验和 | 由内容算出来的一个数。这个例子里恰好等于 6。 |
| 16 | `06` | 内容 | 新分数 6。 |

三个字段各解决一个问题。

- **内容长度**放在最前面，所以叫**长度前缀**。有了它，内容可以是任意长度：一条记录可能是「改一个分数」，也可能是「插入一百行」。
- **日志序号**让重放时能核对记录是否连续、有没有漏掉。
- **校验和**是写的人按一个固定算法从内容算出来的数。读的人用同样的算法再算一遍，结果和记录头里存的不一样，就说明内容在磁盘上被改坏了，或者内容没写完。这个例子的算法是「把上一步的结果乘以 31，再加上下一个字节」，只为了能手算。

**改一处，先猜再运行：** 把内容从 `static_cast<char>(6)` 改成两个字节 `{static_cast<char>(6), static_cast<char>(7)}`。输出的第一行变成 `size=18`，长度字段变成 `02 00 00 00`，校验和变成 6 乘 31 加 7，也就是 193，十六进制写作 `c1 00 00 00`。

> 📝 **工程经验**：Hector 的记录头比这里多两样东西，都能在 `src/storage/file_wal_impl.cpp` 里看到。文件开头的注释写着「记录头：u32 payload 长度、u64 lsn、u16 type」，多出来的 2 字节 `type` 说明这条记录是建表、插入还是删除。`FileWal::Append` 里连着两行 `WriteU32(Crc(record.data()))` 和 `WriteU32(Crc(payload))`，说明它有两个校验和：前一个保护记录头的前 14 个字节，后一个保护内容。为什么记录头也要校验？同一个文件开头的注释给了理由：「长度必须先通过头部校验，避免长度字段损坏被误判为尾部写入中断」。如果长度字段自己坏了，读的人会按一个错误的长度去找内容，后面就全乱了。它用的校验算法叫 CRC32C，比乘 31 的办法更能发现成片的损坏。

## 写入要过三道关才算落盘

程序调用 `fwrite` 之后，字节并没有立刻到达磁盘，中间隔着两层缓冲。

```text
你的程序（一个进程）                      操作系统                    存储设备
┌─────────────────────────────┐      ┌──────────────────┐      ┌──────────────┐
│ record 变量                  │      │                  │      │              │
│    │ fwrite                  │      │                  │      │              │
│    ▼                         │      │                  │      │              │
│ C 标准库为这个文件准备的缓冲区 │─────▶│ 操作系统的文件缓存 │─────▶│ 闪存或磁盘    │
│                              │fflush│                  │fsync │              │
└─────────────────────────────┘      └──────────────────┘      └──────────────┘
   进程崩溃：这里的字节全丢          进程崩溃不丢，断电会丢          断电也不丢
```

图里从左到右是字节要经过的三个地方。最左边的缓冲区在你的进程里，是标准库为了少打扰操作系统而攒数据用的。中间的文件缓存在操作系统里，是操作系统为了少打扰磁盘而攒数据用的。最右边才是断电也不会丢的地方。`fwrite` 只把字节放进最左边，`fflush` 把它们推到中间，`fsync` 这一类调用把它们推到最右边。

[durable.cpp](recovery/durable.cpp) 每推进一步就量一次文件的长度。文件长度是操作系统报告的，所以它反映的是「操作系统已经收到了多少字节」。

```cpp
// 第一步：fwrite 只把 17 个字节放进本程序里为这个文件准备的缓冲区。
if (std::fwrite(record.data(), 1, record.size(), log) != record.size()) { /* 报错并退出 */ }
std::cout << "after fwrite: file has " << fs::file_size(path) << " bytes\n";

// 第二步：fflush 把缓冲区里的字节交给操作系统。别的程序这时才能在文件里读到它们。
if (std::fflush(log) != 0) { /* 报错并退出 */ }
std::cout << "after fflush: file has " << fs::file_size(path) << " bytes\n";

// 第三步：请求操作系统把它缓存里的这些字节写到存储设备上。
const bool synced = sync_to_disk(log);
```

运行 `s09_durable`，输出如下。

```text
after fwrite: file has 0 bytes
after fflush: file has 17 bytes
after sync: file has 17 bytes, synced=1
```

第一行是最值得记住的：`fwrite` 已经成功返回，文件却还是 0 字节，17 个字节全在进程自己的缓冲区里。

| 阶段 | 字节在哪里 | 由哪个调用推进到下一阶段 | 此刻进程崩溃，字节还在吗 | 此刻断电，字节还在吗 |
| ---: | --- | --- | --- | --- |
| 1 | 程序自己的变量里，刚编码好。 | `fwrite` | 不在。 | 不在。 |
| 2 | 标准库的缓冲区里，仍属于本进程。 | `fflush` | 不在。 | 不在。 |
| 3 | 操作系统的文件缓存里。 | `fsync`，macOS 上要用 `F_FULLFSYNC` | 在。操作系统稍后会替你写盘。 | 不一定。 |
| 4 | 存储设备上。 | 无 | 在。 | 在。 |

第三步的函数 `sync_to_disk` 是这样写的。

```cpp
bool sync_to_disk(std::FILE* file) {
    const int fd = fileno(file);  // 取出这个文件在操作系统那里的编号，叫文件描述符。
#ifdef F_FULLFSYNC
    return fcntl(fd, F_FULLFSYNC) == 0;  // macOS 上 fsync 不保证写穿磁盘自己的缓存，要用这个请求。
#else
    return fsync(fd) == 0;
#endif
}
```

`std::FILE*` 是标准库层面的文件对象，操作系统只认一个整数编号，叫**文件描述符**，`fileno` 负责换算。`fsync(fd)` 是 macOS 和 Linux 都有的系统调用，意思是「把这个文件的缓存写到设备上，写完再返回」。macOS 有一点特殊：它的 `fsync` 只保证数据交到了存储设备手里，而设备自己可能还有一层缓存。要连这一层也写穿，得用 `fcntl(fd, F_FULLFSYNC)`。`#ifdef F_FULLFSYNC` 的意思是「如果这个系统定义了 `F_FULLFSYNC` 就编译第一种写法，否则编译第二种」，这样同一份源码在两个系统上都能用。

**改一处，亲眼看字节丢掉：** 在第一条 `std::cout` 的位置插入一行 `_exit(0);`。`_exit` 让进程立刻结束，不做任何收尾，用它可以模拟进程突然崩溃。运行以后程序什么也不打印。到临时目录里看（终端执行 `ls -l "$TMPDIR/s09_durable.log"`），文件存在，长度是 0：17 个字节随进程一起消失了。看完用 `rm "$TMPDIR/s09_durable.log"` 删掉它，再把代码改回去。

为什么不每次都同步？因为同步很慢。在本机实测，连续 50 次「写 8 个字节、`fflush`、`F_FULLFSYNC`」用了大约 82 毫秒，把最后一步换成 `fsync` 只用了大约 1 毫秒，完全不同步则更快。所以真实系统只在「必须保证不丢」的那一刻同步，也就是回复客户端「写入成功」之前。

> 📝 **工程经验**：Hector 把「追加」和「同步」做成两个函数，各管一段。`src/storage/storage.cppm` 里 `Wal::Append` 的注释是「写入缓冲并分配下一个 LSN，不保证持久化」，它只做到阶段 2。`FullSync`（`src/storage/file_wal_impl.cpp`）只有一个判断：`std::fflush(file) != 0 || ::fcntl(::fileno(file), F_FULLFSYNC) != 0`，先推到阶段 3，再推到阶段 4，和上面的 `sync_to_disk` 是同一个写法。引擎的 `Engine::LogOnline`（`src/core/engine_impl.cpp`）先 `wal_->Append` 再 `wal_->SyncUpTo`，同步成功才把序号交回去，所以客户端收到成功回复时，这条记录一定已经到了阶段 4。Infinity 多了一步合并：`src/storage/wal/wal_manager_impl.cpp` 里一次取出一批事务，逐个追加，然后只调用一次 `wal_handle_->Sync()`，那一行上面的注释写着 `this fsync makes the whole batch durable`。一批只同步一次，可以省下大部分等待，这个办法叫组提交。

## 只写了半条记录：识别并丢弃撕裂的尾部

断电可能发生在任何一刻，包括一条记录的 17 个字节刚写出去 10 个的时候。重启以后，日志文件的末尾就多了一段不完整的字节，叫**撕裂的尾部**。有了记录头，读的人只用三条规则就能把它认出来。

1. 剩下的字节不够一个记录头（16 字节），停。
2. 记录头说内容有若干字节，剩下的字节不够，停。
3. 字节数够，但重新算出的校验和与记录头里的不一样，停。

停下的位置之前都是完整的记录，之后的字节全部丢弃。这三条规则写在 [log_format.h](recovery/log_format.h) 的 `scan` 函数里。

```cpp
while (pos < data.size()) {
    if (data.size() - pos < header_size) {
        result.stopped = "short header";  // 剩下的字节连记录头都不够。
        break;
    }
    const std::size_t length = get(data, pos, 4);
    if (data.size() - pos - header_size < length) {
        result.stopped = "short payload";  // 记录头说的内容长度，文件里没有那么多。
        break;
    }
    const std::string payload = data.substr(pos + header_size, length);
    if (get(data, pos + 12, 4) != checksum(payload)) {
        result.stopped = "bad checksum";  // 字节数够，但内容和校验和对不上。
        break;
    }
    result.last_number = get(data, pos + 4, 8);
    result.last_payload = payload;
    pos += header_size + length;
    result.valid_end = pos;  // 最后一条完整记录结束的位置。
}
```

[torn.cpp](recovery/torn.cpp) 先写三条记录（分数依次改成 4、6、9），每条 17 字节，共 51 字节。然后用 `fs::resize_file` 把文件截短，模拟第 3 条记录只写出了一部分。最后再模拟另一种损坏：长度不变，把第 2 条记录的内容改掉一个字节。运行 `s09_torn`，输出如下。

```text
complete: size=51 replayed=3 score=9 dropped=0 stopped=end
cut: size=50 replayed=2 score=6 dropped=16 stopped=short payload
cut: size=40 replayed=2 score=6 dropped=6 stopped=short header
cut: size=34 replayed=2 score=6 dropped=0 stopped=end
flipped: size=51 replayed=1 score=4 dropped=34 stopped=bad checksum
```

| 文件长度 | 第 3 条记录的状态 | 触发哪条规则 | 重放到第几条 | 恢复出的分数 | 丢弃的字节数 |
| ---: | --- | --- | ---: | ---: | ---: |
| 51 | 完整。 | 没有触发，读到了文件末尾。 | 3 | 9 | 0 |
| 50 | 记录头 16 字节完整，内容缺 1 字节。 | 规则 2。 | 2 | 6 | 16 |
| 40 | 记录头只写了 6 字节。 | 规则 1。 | 2 | 6 | 6 |
| 34 | 完全没写。 | 没有触发。 | 2 | 6 | 0 |
| 51，第 2 条内容被改 | 第 2 条的校验和对不上。 | 规则 3。 | 1 | 4 | 34 |

最后一行要多想一步。第 2 条坏了，第 3 条明明是完整的，为什么也丢掉？因为日志是按顺序重放的，跳过第 2 条直接做第 3 条，得到的可能是一个从来没有存在过的状态。所以一旦遇到坏记录，后面的一律不要。

**改一处，先猜再运行：** 把循环里的 `{50U, 40U, 34U}` 改成 `{17U}`，文件里只剩第 1 条记录，输出 `cut: size=17 replayed=1 score=4 dropped=0 stopped=end`。再改成 `{16U}`：只有一个记录头、没有内容，输出 `replayed=0 score=0 dropped=16 stopped=short payload`。

### 认出来以后还要做两件事

只跳过坏字节还不够。如果接着往文件末尾追加新记录，新记录会排在那半条垃圾后面，下次启动扫描到垃圾就停了，永远读不到它。所以完整的恢复有三步，[recover.cpp](recovery/recover.cpp) 把它们走了一遍。

```cpp
// 第一件事：从头扫描，找到最后一条完整记录，把分数恢复出来。
const wal::Scan found = wal::scan(read_all(path));

// 第二件事：把文件截短到最后一条完整记录的末尾。不截短的话，新记录会接在半条垃圾后面。
fs::resize_file(path, found.valid_end);

// 第三件事：从下一个序号继续追加。std::ios::app 表示每次写入都接在文件末尾。
std::ofstream(path, std::ios::binary | std::ios::app) << wal::encode(found.last_number + 1, std::string{static_cast<char>(9)});
```

运行 `s09_recover`，输出如下。44 是两条完整记录的 34 字节加上第 3 条的前 10 个字节。

```text
restart: size=44 replayed=2 score=6
truncated: size=34
appended: size=51 replayed=3 score=9
```

**改一处，先猜再运行：** 注释掉 `fs::resize_file(path, found.valid_end);` 这一行。新记录被写在第 44 字节之后，文件变成 61 字节，而再次扫描仍然在第 34 字节处停下。输出的第二、三行变成 `truncated: size=44` 和 `appended: size=61 replayed=2 score=6`：刚写进去的第 3 条记录读不出来。

> 📝 **工程经验**：Hector 里这两步各有一处，都在 `src/storage/file_wal_impl.cpp`。判断在 `ParseSegment`：它先算 `remaining >= header_size`（规则 1），再算 `remaining - header_size >= length`（规则 2），不满足就走进 `if (!complete)` 分支。截短在 `FileWal` 打开文件的地方：`if (scan.last_valid_end < scan.last_file_size)` 成立时调用 `fs::resize_file(last.path, scan.last_valid_end, ec)`，并打印一行 `torn tail, truncated {} bytes` 的警告。还有一条容易忽略的规则写在 `ParseSegment` 的参数 `allow_torn_tail` 上：**只有最后一个日志文件的尾部允许不完整**。尾部字节数不够可以解释为「断电时正在写」，其他文件里出现半条记录就只能是数据坏了。Hector 对校验和更严格：字节数够而 `payload_crc != Crc(payload)` 时，不管这条记录在哪个位置，都返回 `DataLossError` 并拒绝启动，而不是像我们的 `scan` 那样悄悄丢掉后面的记录。同一个函数里还有一句 `if (lsn != next_lsn)`，序号不连续也按数据损坏处理。

## 崩溃发生在各个时间点，重启后能恢复出什么

把「三道关」和「撕裂的尾部」合起来，就能回答任何一个时间点的问题。假设检查点里的分数是 4，进度是 1，现在客户端请求把分数改成 6（第 2 条修改）。服务端的步骤是：追加日志、同步、改内存、回复客户端。

| 崩溃发生在什么时候 | 磁盘上的日志 | 客户端收到成功回复了吗 | 重启后的分数 | 原因 |
| --- | --- | --- | ---: | --- |
| 第 2 条记录还在阶段 1 或阶段 2（进程自己的缓冲区）。 | 只有第 1 条。 | 没有。 | 4 | 字节随进程消失，日志里没有这条修改。 |
| 第 2 条记录在阶段 3，随后断电，设备上只落下了一半。 | 第 1 条加半条。 | 没有。 | 4 | 半条记录被三条规则识别出来并截掉。 |
| 第 2 条记录已到阶段 4，内存还没来得及改。 | 完整的两条。 | 没有。 | 6 | 重放第 2 条。 |
| 第 2 条记录已到阶段 4，内存也改了，已经回复。 | 完整的两条。 | 收到了。 | 6 | 重放第 2 条。 |

对比第一行和最后一行，就明白了为什么必须「同步成功以后才回复」：只有这样，客户端收到成功时，数据才一定找得回来。

第三行值得多看一眼：客户端没有收到回复，重启后修改却生效了。这是允许的。日志保证的是「回复了成功就一定在」，不保证「没回复就一定不在」。客户端没收到回复时，正确的做法是重新查询一次，或者把同一个请求再发一遍，所以数据库的写入接口通常设计成重复执行也不会出错（Hector 的 `Upsert` 就是：主键存在就覆盖）。

## 保存检查点：写临时文件、同步、改名

检查点要把「数据」和「进度」一起保存。`checkpoint.cpp` 里有一句注释「假设这次保存同时记下了数据和进度」，现在来兑现这个假设。直接覆盖原来的检查点文件不行：覆盖到一半断电，文件里前一半是新的、后一半是旧的，而旧的那一份已经被盖掉，再也找不回来了。

办法是不碰旧文件。[rename.cpp](recovery/rename.cpp) 的步骤如下。

```cpp
// 新内容先写进临时文件。这一步中途断电，正式文件一个字节也没有动过。
if (!write_synced(pending, "value=6 through=2\n")) {
    return 1;
}
std::cout << "before rename: " << read_line(official) << '\n';

// 改名是一步完成的：改名之前读到完整的旧文件，改名之后读到完整的新文件。
fs::rename(pending, official);

// 「这个名字指向哪个文件」记在目录里，所以目录本身也要同步一次。
const int dir_fd = open(dir.c_str(), O_RDONLY);
const bool dir_synced = dir_fd >= 0 && fsync(dir_fd) == 0;
```

`write_synced` 做的就是上一节的三道关：`fwrite`、`fflush`、`fsync`。关键在 `fs::rename`：操作系统保证改名是**原子**的，意思是它没有「做了一半」的中间状态，任何时刻去读 `checkpoint` 这个名字，得到的要么是完整的旧文件，要么是完整的新文件。运行 `s09_rename`，输出如下。

```text
before rename: value=4 through=1
after rename: value=6 through=2
tmp_exists=0 dir_synced=1
```

| 断电发生在哪一步之后 | `checkpoint` 的内容 | `checkpoint.tmp` | 重启后从哪里恢复 |
| --- | --- | --- | --- |
| 临时文件写了一半。 | 完整的旧内容。 | 残缺，启动时直接删掉。 | 旧检查点加上它之后的全部日志。 |
| 临时文件已写完并同步。 | 完整的旧内容。 | 完整，但还没生效，同样删掉。 | 同上。 |
| 已经改名，目录还没同步。 | 可能是旧的，也可能是新的，但一定是完整的。 | 可能还在，也可能不在。 | 读到哪一份就从哪一份的进度开始重放，结果相同。 |
| 目录也同步了。 | 完整的新内容。 | 不存在。 | 新检查点加上它之后的日志。 |

为什么最后还要同步目录？文件的内容和「这个名字对应哪个文件」是分开存放的，后者是目录的内容。改名修改的是目录，它也先停在操作系统的缓存里。只有同步过目录，才能确定重启后 `checkpoint` 这个名字指向的是新文件。所以**在目录同步之前，不能删除旧检查点所依赖的日志**，否则重启后读到的是旧检查点，要重放的日志却没了。

**改一处，先猜再运行：** 把 `fs::rename(pending, official);` 注释掉，模拟「改名之前断电」。输出变成 `after rename: value=4 through=1` 和 `tmp_exists=1`：正式文件完好，临时文件留在一旁。

> 📝 **工程经验**：Hector 的 `FileWal::SaveSnapshot`（`src/storage/file_wal_impl.cpp`）把这几步的顺序写得很清楚，值得逐行对照。它先调用 `WriteSnapshot(pending, lsn, save)` 写 `snapshot.tmp`；再准备好下一个日志文件并同步，这里有一句注释「改名之前仍可以单凭旧快照和原日志恢复」；然后才 `std::rename(pending.c_str(), (dir_ / kSnapshot).c_str())`；紧接着 `SyncDirectory(dir_)`；最后才删除已经被快照覆盖的旧日志文件，删除之前的注释是「只在目录落盘后回收」。`SyncDirectory` 的写法和上面一样：`::open(dir.c_str(), O_RDONLY | O_DIRECTORY)` 打开目录，再对它 `::fsync`。

## 把顺序连起来：一次写入的四步

这一篇讲的全是「写」这一侧。一次完整的写入还要让读者在合适的时刻看到它，顺序是固定的四步：**追加日志，同步到设备，修改内存，对读者发布**。

- 前两步和后两步不能对调。如果先改内存再记日志，查询可能读到一行重启以后就消失的数据。
- 第三步和第四步也要分开。一行数据有好几列，要一列一列写，写到一半时读者不应该看见这一行。所以写完以后还要有一个「发布」的动作，读者只看已发布的行。

发布是并发问题，要用第 8 章的原子变量，[第 8 章第 3 篇](../08-concurrency/3-atomic.md)有它的时间线。[第 12 章](../12-mini-engine/README.md)的第 4 步和第 5 步会让你把这四步装进同一张表里：第 4 步加上日志和重放，第 5 步加上发布。

下一篇：[读真实工程、小结、练习和自测](5-summary.md)
