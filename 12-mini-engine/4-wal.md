# 第 4 步：写日志，重启后重放

上一步：[主键、删除和更新](3-delete.md)

第 3 步的表只活在内存里。这一步把第 9 章第 4 篇的预写日志接上去：每次修改先写一条日志并同步到存储设备，再改内存；程序重新启动时，把日志从头重放一遍，表就回来了。如果还没读过[第 9 章第 4 篇](../09-storage/4-wal.md)，请先读它，这一步是把那里的几个小示例拼成一个能用的东西。

代码在 [step4-wal/](step4-wal) 目录，演示是 `s12_step4_demo`，测试是 `s12_step4_test`。这一步用了 macOS 和 Linux 才有的同步调用，在 Windows 上没有这两个目标。

## 1. 两层：日志不认识表，表不认识文件

这一步新增了两个类，各管一件事。

| 类 | 文件 | 它知道什么 | 它不知道什么 |
| --- | --- | --- | --- |
| `Log` | [log.h](step4-wal/log.h)、[log.cpp](step4-wal/log.cpp) | 文件、记录头、校验和、同步、残缺的尾部。 | 记录的内容是什么意思。对它来说内容只是一串字节。 |
| `Store` | [store.h](step4-wal/store.h)、[store.cpp](step4-wal/store.cpp) | 一次更新或删除怎样编码成字节，怎样应用到表上。 | 字节怎样落到磁盘上。 |

第 3 步的 `step3::Table` 一行没改，`Store` 把它当成员包在里面。这样分层以后，每一层都可以单独测试、单独替换。

```cpp
class Store {
    ...
private:
    void apply(const std::string& payload);  // 把一条日志记录的内容应用到表上。在线写入和重放都走它。

    step3::Table table_;  // 写在 log_ 前面：log_ 的构造函数在重放时就要用到 table_。
    Log log_;
};
```

两个成员的声明顺序是有讲究的。第 4 章讲过，成员按声明顺序构造。`log_` 一构造就开始重放，重放要往 `table_` 里写，所以 `table_` 必须先构造好。把这两行对调，程序会在构造时往一个还没构造的表里写数据。

## 2. 一次写入：先日志，后内存

```cpp
void Store::upsert(int key, int label, const Point& point) {
    // 内容的布局：1 字节操作类型、4 字节主键、4 字节标签、4 个 4 字节的小数，一共 25 字节。
    std::string payload{kind_upsert};
    put(payload, static_cast<std::uint32_t>(key), 4);
    put(payload, static_cast<std::uint32_t>(label), 4);
    for (float value : point) {
        put(payload, std::bit_cast<std::uint32_t>(value), 4);  // 把小数的 4 个字节原样当成整数来存。
    }
    log_.append(payload);  // 第一步：记日志并同步。这一步失败会抛出异常，内存里的表不会被改动。
    apply(payload);        // 第二步：日志已经落盘，再改内存。
}
```

一条更新记录在文件里是 16 字节的记录头加 25 字节的内容，共 41 字节。

| 字节位置 | 长度 | 内容 | 属于哪一层 |
| --- | ---: | --- | --- |
| 0 至 3 | 4 | 内容长度，这里是 25。 | `Log` 的记录头 |
| 4 至 11 | 8 | 序号，从 1 开始连续递增。 | `Log` 的记录头 |
| 12 至 15 | 4 | 内容的校验和。 | `Log` 的记录头 |
| 16 | 1 | 操作类型：1 是更新，2 是删除。 | `Store` 的内容 |
| 17 至 20 | 4 | 主键。 | `Store` 的内容 |
| 21 至 24 | 4 | 标签。 | `Store` 的内容 |
| 25 至 40 | 16 | 四个坐标，每个 4 字节。 | `Store` 的内容 |

`std::bit_cast<std::uint32_t>(value)` 是 C++20 的函数，意思是「这 4 个字节一个都不改，只是换一种类型来看」。小数不能用移位运算拆成字节，所以先把它看成一个 32 位整数，再用和整数一样的办法按小端序写出去。读的时候反过来。

`Log::append` 就是第 9 章的三道关。

```cpp
bool ok = std::fwrite(record.data(), 1, record.size(), file_) == record.size();  // 进入程序自己的缓冲区。
ok = ok && std::fflush(file_) == 0;                                              // 交给操作系统。
#ifdef F_FULLFSYNC
ok = ok && fcntl(fileno(file_), F_FULLFSYNC) == 0;  // 让操作系统把它写到存储设备上（macOS）。
#else
ok = ok && fsync(fileno(file_)) == 0;               // 其他系统用 fsync。
#endif
if (!ok) {
    throw std::runtime_error("cannot persist log record");
}
++last_number_;  // 同步成功以后，这条记录才算数。
```

三步里任何一步失败都会抛出异常，`upsert` 的第二步 `apply` 就不会执行。所以「日志里没有，内存里却有」的情况不会发生。

删除有一个小区别：先校验，再写日志。

```cpp
bool Store::erase(int key) {
    if (!table_.contains(key)) {
        return false;  // 先校验。不会生效的操作不写日志。
    }
    ...
```

删除一个不存在的主键什么也不会改变，把它记进日志只会让日志变长、重放变慢。

## 3. 重新启动：重放

`Store` 的构造函数只有一行，它把「怎样应用一条记录」作为一个 lambda 交给 `Log`。

```cpp
Store::Store(const std::filesystem::path& log_path)
    : log_(log_path, [this](const std::string& payload) { apply(payload); }) {}
```

`Log` 的构造函数做三件事，和第 9 章的 `s09_recover` 一样：从头扫描并把每条完整的记录交给 `replay`；截掉残缺的尾部；用追加方式打开文件。

```cpp
while (data.size() - valid_end >= header_size) {
    const std::size_t length = get(data, valid_end, 4);
    if (data.size() - valid_end - header_size < length) {
        break;  // 记录头说的内容长度，文件里没有那么多字节。
    }
    const std::string payload = data.substr(valid_end + header_size, length);
    if (get(data, valid_end + 12, 4) != checksum(payload) || get(data, valid_end + 4, 8) != last_number_ + 1) {
        break;  // 内容和校验和对不上，或者序号不连续。
    }
    replay(payload);
    ...
```

最关键的设计是：**在线写入和重放走的是同一个 `apply` 函数。** `upsert` 把参数编码成字节，写日志，然后调用 `apply` 去解码这些字节并修改表；重放时读出同样的字节，调用同一个 `apply`。这保证了重放出来的表和崩溃之前的表完全一样。如果在线写入直接调用 `table_.upsert(key, label, point)`，重放走另一段代码，两段代码迟早会因为某次修改而不一致，那时重启后的数据就和重启前不同了，而且很难发现。

## 4. 跟着演示走一遍

[step4-wal/main.cpp](step4-wal/main.cpp) 用三对花括号模拟三次运行程序。每对花括号结束时 `store` 析构，内存里的表消失，只有日志文件留在临时目录里。运行 `s12_step4_demo`。

```text
log bytes=164
replayed=4 dropped=0 live=4
c1=6 distance_squared=0.06
c1=4 distance_squared=0.10
replayed=4 dropped=10 live=4
c1=6 distance_squared=0.06
c1=4 distance_squared=0.10
```

| 第几次运行 | 做了什么 | 日志文件 | 打开时重放 | 表 |
| ---: | --- | --- | --- | --- |
| 1 | 四次 `upsert`。 | 从空增长到 164 字节，也就是 4 条 41 字节的记录。 | 0 条。 | 4 行，退出时消失。 |
| 2 | 只查询。 | 164 字节，不变。 | 4 条。 | 重放出 4 行，答案是 6 和 4。 |
| | 在文件末尾追加 10 个垃圾字节，模拟第五次写入只写了一部分就断电。 | 174 字节。 | | |
| 3 | 只查询。 | 打开时截回 164 字节。 | 4 条，丢弃 10 字节。 | 4 行，答案不变。 |

**改一处，先猜再运行：** 把 `store.cpp` 的 `upsert` 里 `log_.append(payload);` 这一行注释掉，只改内存不写日志。输出变成下面这样：第一次运行时一切正常（如果你在那里查询的话），但文件是空的，重启以后什么都没有了。

```text
log bytes=0
replayed=0 dropped=0 live=0
replayed=0 dropped=10 live=0
```

恢复以后再做一个：把 `main.cpp` 里的 `std::string(10, '\x19')` 改成 30 个字节。30 个字节够一个记录头了，但记录头里的「内容长度」是一个巨大的数，文件里没有那么多字节，所以仍然被认出来丢弃，第五行输出是 `replayed=4 dropped=30 live=4`。

## 5. 测试查了什么

`s12_step4_test` 输出 `replayed=1 damaged=1 appended=1 reopened=1`。

| 项目 | 查什么 |
| --- | --- |
| `replayed` | 更新和删除也能重放。删除一个不存在的主键没有写日志，所以五次调用只有 4 条记录。 |
| `damaged` | 把最后一条记录的最后一个字节改坏，重启后只重放前 3 条，丢弃 21 字节（16 字节记录头加 5 字节的删除内容）。那次删除没有生效，被删的主键又回来了。 |
| `appended` | 截短以后继续写，新记录的序号是 4，接在第 3 条后面。 |
| `reopened` | 再重启一次，4 条记录全部重放，没有丢弃任何字节。 |

`appended` 和 `reopened` 合起来查的是第 9 章强调过的那一点：认出残缺的尾部以后必须把它截掉，否则新记录写在垃圾后面，下次就读不到了。

> 📝 **工程经验**：这一步对应 Hector 的两个地方。日志本身是 `src/storage/file_wal_impl.cpp`，第 9 章已经带读过。把日志和表连起来的是 `src/core/engine_impl.cpp`：`Engine::DoWriteRows` 的参数里有一个 `replay_lsn`，它等于 0 表示在线写入，这时才调用 `LogOnline` 写日志；不等于 0 表示正在重放，跳过写日志。两种情况后面执行的是同样的 `ApplyInsert` 和 `Publish`。`Engine::ReplayRecord` 按记录类型解码以后，调用的正是这些 `Do...` 函数。这就是上面说的「在线写入和重放走同一段代码」，Hector 用一个参数区分两种来源，我们用的是同一个 `apply`。`LogOnline` 里还有一处我们没做的处理：追加成功而同步失败时，它把引擎标记成失败状态，之后拒绝所有写入，注释是「记录可能已部分落盘、重启后会被回放，内存不再与 WAL 一致」。我们的版本抛出异常以后还允许继续写，这是一个简化。

> 📝 **工程经验**：这个版本每次修改都做一次完整的同步，第 9 章量过，在这台机器上一次要一毫秒以上，所以每秒最多写几百行。真实的引擎有两个办法。一是让一次请求带很多行，整批只同步一次，Hector 的 `Insert` 接收的就是一个行的数组。二是组提交，把同一时刻到达的多个请求的日志攒在一起同步，Infinity 的 `src/storage/wal/wal_manager_impl.cpp` 是这样做的。另外，日志只增不减也不行，重启要从头重放，日志越长启动越慢。第 9 章的检查点解决这个问题，本章最后的「自己写」任务里有一个可选的挑战就是给这张表加检查点。

## 6. 这一步还缺什么

到这里，这张表能增、能删、能改、能查，重启也不丢数据，但它只能被一个线程使用。如果一个线程在写、另一个线程同时查询，第 8 章讲的数据竞争就来了。最后一步让它可以一边写一边读。

下一步：[一个写者，多个读者](5-concurrent.md)
