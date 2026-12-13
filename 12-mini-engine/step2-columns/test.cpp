// 第 2 步的测试：沿用第 1 步两个测试的全部断言，确认换了存放方式和取前几名的办法之后行为不变。
#include "table.h"

#include <iostream>

int main() {
    step2::Table table;
    table.add(7, {0, 0, 0, 0});
    table.add(2, {0, 0, 0, 3});
    table.add(6, {0, 0, 0, 1});
    const auto hits = table.nearest({0, 0, 0, 0}, 7, 2);
    const bool filtered = hits.size() == 2 && hits[0].label == 6 && hits[0].distance_squared == 1
        && hits[1].label == 2 && hits[1].distance_squared == 9;
    const bool none = table.nearest({0, 0, 0, 0}, 2, 2).empty();

    step2::Table ties;
    ties.add(6, {1, 0, 0, 0});
    ties.add(4, {-1, 0, 0, 0});
    ties.add(6, {0, 0, 0, 0});
    const auto all = ties.nearest({0, 0, 0, 0}, 7, 13);  // 要 13 条，只有 3 行，就只返回 3 条。
    const bool ordered = all.size() == 3 && all[0].distance_squared == 0
        && all[1].label == 6 && all[2].label == 4;       // 距离相同时先写入的标签 6 排在标签 4 前面。
    const auto two = ties.nearest({0, 0, 0, 0}, 7, 2);
    const bool limited = two.size() == 2 && two[1].label == 6;
    const bool zero = ties.nearest({0, 0, 0, 0}, 7, 0).empty();

    std::cout << "filtered=" << filtered << " none=" << none << " ordered=" << ordered
              << " limited=" << limited << " zero=" << zero << '\n';
}
