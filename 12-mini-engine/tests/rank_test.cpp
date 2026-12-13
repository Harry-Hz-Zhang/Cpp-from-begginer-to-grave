#include "mini/table.h"

int main() {
    mini::Table table;
    table.add(6, {1, 0, 0, 0});
    table.add(4, {-1, 0, 0, 0});
    table.add(6, {0, 0, 0, 0});
    const mini::Point query{0, 0, 0, 0};

    // 即使同为标签 6，两行也要各算各的距离。距离相等时保留写入顺序。
    const auto all = table.nearest(query, 7, 13);
    const bool ordered = all.size() == 3
        && all[0].label == 6 && all[0].distance_squared == 0
        && all[1].label == 6 && all[1].distance_squared == 1
        && all[2].label == 4 && all[2].distance_squared == 1;

    // 只取两行时，距离相同的两行中只保留先写入的那一行。
    const auto first_two = table.nearest(query, 7, 2);
    const bool limited = first_two.size() == 2
        && first_two[0].distance_squared == 0 && first_two[1].label == 6;
    return ordered && limited ? 0 : 1;
}
