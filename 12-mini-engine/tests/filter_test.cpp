#include "mini/table.h"

int main() {
    mini::Table table;
    table.add(7, {0, 0, 0, 0});
    table.add(2, {0, 0, 0, 3});
    table.add(6, {0, 0, 0, 1});

    // 标签 7 的点最近，却不满足“小于 7”。名额要让给符合条件的两行。
    const auto hits = table.nearest({0, 0, 0, 0}, 7, 2);
    const bool correct = hits.size() == 2
        && hits[0].label == 6 && hits[0].distance_squared == 1
        && hits[1].label == 2 && hits[1].distance_squared == 9;

    // 边界仍然是严格小于，标签 2 也会被排除。
    const bool none = table.nearest({0, 0, 0, 0}, 2, 2).empty();
    return correct && none ? 0 : 1;
}
