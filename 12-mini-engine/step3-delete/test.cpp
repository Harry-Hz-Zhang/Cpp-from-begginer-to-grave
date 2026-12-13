// 第 3 步的测试：核对主键冲突、更新、删除三件事，以及被删除的行不占前 k 名的名额。
#include "table.h"

#include <iostream>

int main() {
    step3::Table table;
    const bool first = table.insert(1, 6, {0, 0, 0, 1});
    const bool duplicate = table.insert(1, 6, {0, 0, 0, 0});  // 主键 1 已经存在，这次不应当写入。
    table.insert(2, 4, {0, 0, 0, 2});
    const bool unique = first && !duplicate && table.rows() == 2;

    table.upsert(1, 6, {0, 0, 0, 3});  // 主键 1 的新行离查询点更远了。
    const auto hits = table.nearest({0, 0, 0, 0}, 7, 13);
    // 旧行（距离平方 1）不能再出现。总行数变成 3，有效行数仍是 2。
    const bool updated = hits.size() == 2 && hits[0].label == 4 && hits[1].distance_squared == 9
        && table.rows() == 3 && table.live() == 2;

    const bool erased = table.erase(2) && !table.erase(2) && table.live() == 1;
    const auto one = table.nearest({0, 0, 0, 0}, 7, 1);
    const bool skipped = one.size() == 1 && one[0].label == 6;  // 最近的主键 2 已删除，名额让给主键 1。

    // 写满 64 行以后再写一行，位图要用到第二个整数。
    for (int key = 100; key < 170; ++key) {
        table.insert(key, 9, {5, 5, 5, 5});
    }
    // 这 70 行里删掉 1 行剩 69 行，再加上前面留下的主键 1，一共应当查到 70 行。
    const bool wide = table.erase(169) && table.nearest({5, 5, 5, 5}, 10, 100).size() == 70;

    std::cout << "unique=" << unique << " updated=" << updated << " erased=" << erased
              << " skipped=" << skipped << " wide=" << wide << '\n';
}
