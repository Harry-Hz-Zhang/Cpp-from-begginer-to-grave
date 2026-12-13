# 第 5 步：一个写者，多个读者

上一步：[写日志，重启后重放](4-wal.md)

最后一步让这张表可以被多个线程同时使用：写操作排队，一次只做一个；读操作不加锁，随时可以查，也不会被正在进行的写操作挡住。这正是[第 8 章第 5 篇](../08-concurrency/5-service.md)讲的 Hector 的安排。如果还没读过第 8 章第 3 篇的「先写好，再发布」，请先读它。

代码在 [step5-concurrent/](step5-concurrent) 目录，演示是 `s12_step5_demo`，测试是 `s12_step5_test`。这一步把前几步的表、日志和并发控制合进了一个类 `step5::Engine`，日志直接复用第 4 步的 `step4::Log`。

## 1. 直接把第 4 步的表给两个线程用，会出什么事？

假设一个线程调用 `upsert`，另一个线程同时调用 `nearest`。第 3 步的表至少有三处数据竞争。

| 写线程在做什么 | 读线程在做什么 | 后果 |
| --- | --- | --- |
| `labels_.push_back(label)` 发现容量不够，申请新内存，把旧数据搬过去，释放旧内存。 | 正在读 `labels_[row]`，手里还是旧内存的地址。 | 读到已经释放的内存。 |
| 标签列已经追加了新行，向量列还没追加。 | 循环条件 `row < labels_.size()` 让它走到了新行，去向量列读这一行。 | 读到向量列末尾之外。 |
| `deleted_[i] |= ...` 正在修改一个整数。 | 正在读同一个整数。 | 普通整数被同时读写，是数据竞争。 |

三个问题各有一个对策，合起来就是这一步的全部设计。

| 问题 | 对策 | 来自第 8 章的哪个示例 |
| --- | --- | --- |
| 数组搬家。 | 各列在构造时按最大行数一次分配好，以后不再搬动。 | `s08_published` 的前提二 |
| 读到写了一半的行。 | 一个原子的「已发布行数」。写线程先把一行的每一列写完再增加它，读线程只看行号小于它的行。 | `s08_published` |
| 位图被同时读写。 | 位图的每个整数换成 `std::atomic<std::uint64_t>`。 | `s08_counter` |
| 两个写线程互相干扰。 | 一把写锁，所有写操作在它下面排队。 | `s08_mutex` |

## 2. 成员：谁能碰什么

```cpp
std::mutex write_mutex_;  // 写锁：所有写操作在它下面排队，一个做完下一个才开始。

// 三列都按 capacity 预先分配。写线程只写下标不小于 published_ 的位置，读线程只读下标小于它的位置。
std::vector<int> keys_;
std::vector<int> labels_;
std::vector<float> vectors_;
std::vector<std::atomic<std::uint64_t>> deleted_;  // 删除位图。读写线程会同时碰同一个整数，所以用原子类型。

std::size_t written_ = 0;                          // 已经写进各列的行数。只有持写锁的线程读写它。
std::unordered_map<int, std::size_t> key_to_row_;  // 主键到最新行号。也只有持写锁的线程读写它。
std::atomic<std::size_t> published_{0};            // 已发布行数：读线程唯一需要知道的「表有多长」。
```

第 8 章说过，读并发代码的第一件事是弄清每一份数据由谁保护。把它列成表。

| 成员 | 写线程 | 读线程 | 靠什么保证安全 |
| --- | --- | --- | --- |
| `keys_`、`labels_`、`vectors_` | 只写行号不小于 `published_` 的位置。 | 只读行号小于 `published_` 的位置。 | 两边碰的位置不重叠，加上 `release` 和 `acquire` 配对。 |
| `deleted_` | 用 `fetch_or` 置位。 | 用 `load` 读。 | 原子类型。 |
| `published_` | `store`。 | `load`。 | 原子类型。 |
| `written_`、`key_to_row_` | 读和写。 | **完全不碰。** | 写锁。 |
| `log_` | 追加。 | 完全不碰。 | 写锁。 |

`written_` 和 `published_` 是两个不同的数。`written_` 是写线程自己的记账：下一行该写到哪里。`published_` 是给读线程看的。写线程先增加 `written_`，把数据写好，然后才把 `published_` 改成同样的值。

各列不能再用 `push_back`，所以构造函数一次分配到位，这也是 `Engine` 构造时要你给一个 `capacity` 的原因。

```cpp
Engine::Engine(const std::filesystem::path& log_path, std::size_t capacity)
    : keys_(capacity), labels_(capacity), vectors_(capacity * dim), deleted_(capacity / 64 + 1),
      log_(log_path, [this](const std::string& payload) { apply(payload); }) {}
```

## 3. 写：五步，顺序不能动

```cpp
bool Engine::upsert(int key, int label, const Point& point) {
    std::lock_guard lock(write_mutex_);  // 从校验到发布，整个过程只有一个写者。
    if (written_ == labels_.size()) {
        return false;  // 第一步，校验：表已经写满。校验不过就不写日志。
    }
    ...
    log_.append(payload);  // 第二步和第三步：追加日志，同步到存储设备。
    apply(payload);        // 第四步写各列，第五步发布。两步都在 apply 里。
    return true;
}
```

`apply` 里是这一步最要紧的十几行。

```cpp
// 先把新行的每一列写完整。此刻读线程看到的已发布行数还是旧的，不会来读这一行。
const std::size_t row = written_;
keys_[row] = key;
labels_[row] = static_cast<int>(get(payload, 5, 4));
for (std::size_t i = 0; i < dim; ++i) {
    vectors_[row * dim + i] = ...;
}
++written_;
// 再发布。release 保证：读线程用 acquire 读到这个新行数时，上面写进各列的数据它一定看得到。
published_.store(written_, std::memory_order_release);
...
// 最后才给旧行打删除标记。fetch_or 只把这一位改成 1，不影响同一个整数里的其他位。
deleted_[old->second / 64].fetch_or(std::uint64_t{1} << (old->second % 64), std::memory_order_release);
```

下面是更新主键 3 时的时间线。假设表里已有 4 行，主键 3 的旧行在行号 2。右边两列是在这个时刻**开始**的查询会看到什么。

| 步骤 | 写线程 | `published_` | 查询看到行号 2（旧行）吗 | 查询看到行号 4（新行）吗 |
| ---: | --- | ---: | --- | --- |
| 1 | 拿写锁，校验。 | 4 | 看到。 | 看不到。 |
| 2 | 追加日志并同步。 | 4 | 看到。 | 看不到。 |
| 3 | 把新行的三列写进行号 4。 | 4 | 看到。 | 看不到。数据已经在内存里，但行数没变。 |
| 4 | 发布，`published_` 变成 5。 | 5 | 看到。 | **看到。** |
| 5 | 给行号 2 打删除标记。 | 5 | **看不到。** | 看到。 |
| 6 | 放开写锁。 | 5 | 看不到。 | 看到。 |

每一处顺序都有理由。

- **日志在写内存之前**：第 9 章讲过，否则查询可能读到一行重启后会消失的数据。
- **写各列在发布之前**：否则读线程会读到还没写完的行。
- **发布在打删除标记之前**：看第 4 步和第 5 步之间，新旧两行同时可见。如果反过来先打标记再发布，中间会有一个时刻两行都看不见，一次查询会觉得主键 3 凭空消失了。两种不完美里，「短暂地多看到一行旧数据」比「数据丢了」容易接受得多。

## 4. 读：开头读一次行数，之后只认它

```cpp
std::vector<Hit> Engine::nearest(const Point& query, int upper_bound, std::size_t k) const {
    // 查询一开始就把已发布行数读出来，之后整次查询只看这么多行。写线程此后追加的行与这次查询无关。
    const std::size_t count = published_.load(std::memory_order_acquire);
    ...
    for (std::size_t row = 0; row < count; ++row) {
        const bool deleted = (deleted_[row / 64].load(std::memory_order_acquire) >> (row % 64)) & 1U;
```

循环条件是 `row < count`，不是 `row < published_.load()`。行数只读一次，存在局部变量里。这样一次查询看到的是一个固定范围的表，不会查到一半多出几行。整个函数里没有任何锁，写线程正在同步日志（可能要好几毫秒）的时候，查询照常进行。

## 5. 测试：让它们真的同时跑

[step5-concurrent/test.cpp](step5-concurrent/test.cpp) 先写入那四行数据，然后启动一个写线程和两个读线程。写线程追加 200 行，这些行的标签是 5（能通过过滤），坐标是四个 9（离查询点很远）。读线程不停地查询，每次都检查两件事：已发布行数没有变小；前两名是 6 和 4。

```text
published=204 broken=0
c1=6 distance_squared=0.06
c1=4 distance_squared=0.10
```

`broken=0` 说明在写线程追加 200 行的过程中，读线程成百上千次查询没有一次读到错误的结果。但第 8 章说过，结果正确不等于没有数据竞争。真正的验收是用线程检查器构建这个测试再运行，本机运行三次，没有任何报告。你可以在项目之外的目录里这样做。

```bash
cd 12-mini-engine
c++ -std=c++20 -g -fsanitize=thread step4-wal/log.cpp step5-concurrent/engine.cpp step5-concurrent/test.cpp -o /tmp/step5_tsan
/tmp/step5_tsan
```

**改一处，先猜再运行：** 把 `engine.cpp` 的 `apply` 里 `++written_;` 和 `published_.store(...)` 这两行挪到 `const std::size_t row = written_;` 的下一行，也就是先发布、后写各列。普通构建下测试多半仍然打印 `broken=0`，因为新行的旧内容是全 0，写入又极快，读线程很难正好撞上。用上面的命令带线程检查器构建，它立刻报告 `data race`：读线程在 `nearest` 里读 `labels_`，写线程同时在 `apply` 里写它。这个实验说明了为什么并发代码一定要在检查器下测试：顺序写反了，普通测试看不出来。

### 复现「新旧两行同时可见」

上一节的时间线说，第 4 步和第 5 步之间新旧两行同时可见。你可以把它量出来。把测试里写线程的循环体改成反复更新同一个主键：

```cpp
engine.upsert(3, 6, {0.3F, 0.2F, 0.1F, 0.4F});  // 主键 3 的坐标不变，只是不停地重写。
```

每次更新都追加一行同样的「标签 6、距离 0.06」，再给上一行打删除标记。如果读线程正好在两步之间查询，它会看到两行标签 6，前两名就成了 6 和 6，标签 4 被挤了出去，`broken` 加一。本机运行三次，`broken` 分别是 185、190、178。这不是程序写错了，而是这种设计明确接受的现象。想让它不出现，就得让查询和写入互斥，那样查询就会被写入挡住。

> 📝 **工程经验**：这一步的每个成员在 Hector 的 `src/core/table.cppm` 里都有对应：`published_rows_` 上方的注释是「对读者可见的行数：Publish 时 release，读者 load(acquire)」；`tombstones_` 是一个 `ConcurrentBitmap`；写锁 `write_mu_` 在 `Engine` 里（`src/core/core.cppm`），注释是「串行化所有写操作（DDL、DML 与回放）」。`Table::Publish`（`src/core/table_impl.cpp`）只有几行，顺序和我们的一样，注释直接写着理由：「Upsert 的新行先于旧行的墓碑可见」。和我们不同的地方有两处。第一，Hector 的列是分块的（第 2 步的 📝 讲过），所以不需要一个写死的 `capacity` 把内存全占上，块的目录才是一次分配好的。第二，它的主键映射 `pk_to_row_` 允许读线程访问（按主键查一行），所以另外配了一把读写锁 `pk_mu_`；我们的 `key_to_row_` 只有写线程用，就不需要。

> 📝 **工程经验**：并发测试该怎么写，这个测试是一个小样板，Hector 的 `tests/core/engine_test.cpp` 里的 `ConcurrentSearchDuringSnapshotRebuild` 等几个测试也是同样的结构。要点有三个。第一，找一个**不变量**，也就是不管线程怎样交错都必须成立的事实，比如这里的「前两名永远是 6 和 4」「行数只增不减」，让读线程反复检查它。第二，读线程不能只跑一次，要在写线程工作的整个期间不停地跑，才有机会撞上那个很窄的出错窗口。第三，一定在线程检查器下运行，因为不变量查不出所有的数据竞争。本章的 `CMakeLists.txt` 给这个测试设了 30 秒的时限，并发程序写错了经常是卡住，时限能让测试失败而不是永远挂着。

## 6. 五步走完了

回头看这张表是怎样长出来的。

| 步骤 | 加了什么 | 第几章的知识 | 对应 Hector 的哪里 |
| ---: | --- | --- | --- |
| 1 | 写入、过滤、排序。 | 第 2 至 7 章 | `FlatIndex::Search` |
| 2 | 列存，容量为 k 的堆。 | 第 9、10 章 | `columns.cppm`、`top_k.cppm` |
| 3 | 主键、删除位图、更新。 | 第 9 章 | `table.cppm` 的 `tombstones_`、`pk_to_row_` |
| 4 | 日志、同步、重放。 | 第 9 章 | `file_wal_impl.cpp`、`Engine::DoWriteRows` |
| 5 | 写锁、发布行数。 | 第 8 章 | `Table::Publish`、`Table::Search` |

每一步的演示都用同样的四行数据和同一个查询，答案始终是 6 和 4。功能在一步一步增加，对外的行为没有变，每一步都有测试守着。真实的工程也是这样长大的。

下一篇：[自己从空目录写一遍、小结、练习和自测](6-yourself.md)
