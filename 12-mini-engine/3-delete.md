# 第 3 步：主键、删除和更新

上一步：[按列存放，用堆保留前 k 名](2-columns.md)

到现在为止，表里的行只能加。这一步给每行一个**主键**（一个用来唯一指认这一行的编号），然后支持三种操作：主键不能重复的插入、删除、更新。代码在 [step3-delete/](step3-delete) 目录，演示是 `s12_step3_demo`，测试是 `s12_step3_test`。

## 1. 先看问题：从中间删掉一行有多麻烦

列存里，行号就是下标。假设要删掉第 1 行。

```text
删除之前:   行号  0    1    2    3
           标签 [2]  [4]  [6]  [8]

真的删掉:   行号  0    1    2
           标签 [2]  [6]  [8]        标签 6 的行号从 2 变成了 1，标签 8 从 3 变成了 2。
```

后面每一行的行号都变了。标签列要搬，向量列要搬，将来每一个记着行号的地方（比如第 10 章的图索引，邻居名单里存的全是行号）都要跟着改。如果这时有查询正在进行，它手里的行号就指向了别的行。

所以数据库几乎都不这样做。它们的办法是：**行只追加，永远不搬动；删除只是打一个标记。**

## 2. 三个新成员

```cpp
std::vector<int> keys_;       // 主键列。
std::vector<int> labels_;     // 标签列。
std::vector<float> vectors_;  // 向量列。
// 删除位图：每行占 1 位，64 行共用一个整数。行只追加不搬动，所以删除只是把这一位改成 1。
std::vector<std::uint64_t> deleted_;
// 主键到「最新那一行」行号的映射。被删除的主键不在里面。
std::unordered_map<int, std::size_t> key_to_row_;
```

| 成员 | 回答什么问题 | 谁用它 |
| --- | --- | --- |
| `keys_` | 第 i 行的主键是什么？ | 这一步暂时只写不读，第 4 步重放日志和第 5 步都会用到。 |
| `deleted_` | 第 i 行被删除了吗？ | 查询的每一轮循环。 |
| `key_to_row_` | 主键 k 现在在哪一行？ | 插入（查重）、删除和更新（找旧行）。 |

**位图**是用一个二进制位表示一行的状态，1 表示已删除。一个 `std::uint64_t` 有 64 位，管 64 行。

```cpp
void mark_deleted(std::size_t row) { deleted_[row / 64] |= std::uint64_t{1} << (row % 64); }
bool is_deleted(std::size_t row) const { return (deleted_[row / 64] >> (row % 64)) & 1U; }
```

`row / 64` 算出这一行归第几个整数管，`row % 64` 算出是这个整数里的第几位。`std::uint64_t{1} << n` 得到一个只有第 n 位是 1 的数；`|=` 把这一位置成 1，其他位不动。读的时候把那一位右移到最低位，再用 `& 1U` 取出来。第 70 行归第 1 个整数的第 6 位管。

为什么不用 `std::vector<bool>` 或者每行一个 `bool`？每行一个 `bool` 占一个字节，是位图的八倍；一百万行的位图只有 125 KB，查询时几乎总在缓存里。更重要的原因在第 5 步：我们需要让写线程打标记的同时读线程能安全地读，`std::uint64_t` 可以直接换成原子类型，`std::vector<bool>` 不行。

## 3. 三种操作

```cpp
bool Table::insert(int key, int label, const Point& point) {
    if (key_to_row_.contains(key)) {
        return false;
    }
    key_to_row_[key] = append(key, label, point);
    return true;
}

void Table::upsert(int key, int label, const Point& point) {
    const auto old = key_to_row_.find(key);
    const std::size_t row = append(key, label, point);  // 先把新行写好。
    if (old != key_to_row_.end()) {
        mark_deleted(old->second);  // 再给旧行打删除标记。旧行的数据原地不动。
    }
    key_to_row_[key] = row;  // 主键从此指向新行。
}

bool Table::erase(int key) {
    const auto found = key_to_row_.find(key);
    if (found == key_to_row_.end()) {
        return false;
    }
    mark_deleted(found->second);
    key_to_row_.erase(found);
    return true;
}
```

`upsert` 这个词是 update 和 insert 拼起来的：有就更新，没有就插入。注意这里**没有「原地修改」这种操作**。更新一行等于追加一行新的，再把旧的那行标成已删除。

查询只比第 2 步多了一个条件。

```cpp
// 和第 2 步相比只多了一个条件：被删除的行直接跳过，不占名额。
if (is_deleted(row) || labels_[row] >= upper_bound) {
    continue;
}
```

## 4. 跟着演示走一遍

[step3-delete/main.cpp](step3-delete/main.cpp) 先写入五行：主键 3 那一行的坐标故意写错（四个 9），主键 5 是一行多余的数据，坐标正好等于查询点。然后用一次更新和一次删除，把数据改回最初那四行。运行 `s12_step3_demo`。

```text
before: rows=5 live=5
c1=5 distance_squared=0.00
c1=4 distance_squared=0.10
after: rows=6 live=4
c1=6 distance_squared=0.06
c1=4 distance_squared=0.10
```

`rows` 是写入过多少行，`live` 是还有效的行数。下面是三个时刻表里的样子。

| 时刻 | 行号 0 | 行号 1 | 行号 2 | 行号 3 | 行号 4 | 行号 5 | `key_to_row_`（主键：行号） |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 五次插入之后 | 主键 1 | 主键 2 | 主键 3，坐标写错 | 主键 4 | 主键 5 | | 1：0，2：1，3：2，4：3，5：4 |
| `upsert(3, ...)` 之后 | 主键 1 | 主键 2 | 主键 3，**已删除** | 主键 4 | 主键 5 | 主键 3，正确坐标 | 1：0，2：1，**3：5**，4：3，5：4 |
| `erase(5)` 之后 | 主键 1 | 主键 2 | 主键 3，已删除 | 主键 4 | 主键 5，**已删除** | 主键 3 | 1：0，2：1，3：5，4：3 |

最后表里有 6 行，其中 4 行有效，查询结果回到了 6 和 4。被删除的两行数据还原封不动地躺在各列里，只是查询跳过它们。

**改一处，先猜再运行：** 把 `main.cpp` 里的 `table.erase(5);` 注释掉。第二段输出变成 `after: rows=6 live=5`，前两名是 `c1=5`（距离 0.00）和 `c1=6`（距离 0.06）。恢复以后再做第二个实验：把 `table.cpp` 查询里的 `is_deleted(row) ||` 删掉。这次是 `after: rows=6 live=4`，前两名却仍然是 5 和 6：行数统计是对的，已删除的行却被查出来了。两个实验的查询结果一样，原因完全不同，`rows` 和 `live` 这两个数帮你把它们区分开。

## 5. 测试查了什么

`s12_step3_test` 输出 `unique=1 updated=1 erased=1 skipped=1 wide=1`，五项各查一件事。

| 项目 | 查什么 |
| --- | --- |
| `unique` | 同一个主键插入两次，第二次返回 `false`，行数不增加。 |
| `updated` | 更新以后旧行不再出现在结果里；总行数加一，有效行数不变。 |
| `erased` | 删除存在的主键返回 `true`，再删一次返回 `false`。 |
| `skipped` | 最近的那一行被删除后，只要 1 条时，名额让给下一行，而不是返回空。 |
| `wide` | 写到 64 行以上，位图用到了第二个整数，照样正确。 |

`skipped` 对应第 1 步末尾「想一想」的那个陷阱：如果先取前 k 名、再去掉已删除的，结果就会不足 k 条。过滤必须在进堆之前。`wide` 是典型的边界测试：位图的代码里有 `/ 64` 和 `% 64`，那么 63、64、65 附近就是最容易出错的地方，测试要专门踩过去。

> 📝 **工程经验**：这一步对应 Hector 的 `src/core/table.cppm` 末尾的几个成员，名字都能对上：`primary_keys_` 是主键列，`tombstones_` 是删除位图（它把删除标记叫墓碑），`pk_to_row_` 是主键到行号的映射，注释是「主键到最新 row id 的映射」。更新的做法在 `src/core/table_impl.cpp` 的 `Table::PrepareInsert` 里：发现主键已存在而且这次是 upsert，就 `batch.tombstoned_row_ids.push_back(existing->second)`，把旧行号记下来，等新行写好以后再统一打标记。为什么更新不直接改旧行？一行有好几列，改到一半时查询读到的是半新半旧的数据。追加新行再标记旧行，查询在任何时刻看到的要么是完整的旧行，要么是完整的新行。

> 📝 **工程经验**：只打标记不回收，被删除的行会越积越多，既占内存，又让图搜索绕远路。所以还需要一个后台的整理动作，在空闲时把有效的行重新写一份紧凑的。Hector 的 `Table::RebuildDeleted`（`src/core/snapshot_impl.cpp`）里有一个具体的阈值：`graph->DeletedNodes(tombstones_) * 5 > graph->Size()`，也就是图里超过五分之一的点已被删除时才重建这张图。「标记删除加定期整理」是存储系统里非常普遍的做法，第 9 章的检查点加日志截断是同一个思路。

## 6. 这一步还缺什么

程序一退出，所有数据就没了。下一步给它加上第 9 章的预写日志，让它重启以后能把数据找回来。这一步的「只追加、不原地修改」会让下一步容易很多：每一次操作正好对应一条日志记录。

下一步：[写日志，重启后重放](4-wal.md)
