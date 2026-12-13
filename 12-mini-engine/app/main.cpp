#include "mini/table.h"

#include <iomanip>
#include <iostream>

int main() {
    // 数据取自 Infinity 的 embedding_float_dim4.csv。第一列的整数用作标签。
    mini::Table table;
    table.add(2, {0.1F, 0.2F, 0.3F, -0.2F});
    table.add(4, {0.2F, 0.1F, 0.3F, 0.4F});
    table.add(6, {0.3F, 0.2F, 0.1F, 0.4F});
    table.add(8, {0.4F, 0.3F, 0.2F, 0.1F});

    // 在标签小于 7 的行里，取离 query 最近的两行。
    const mini::Point query{0.3F, 0.3F, 0.2F, 0.2F};
    const auto hits = table.nearest(query, 7, 2);

    std::cout << std::fixed << std::setprecision(2);  // 只改变打印格式，保留两位小数。
    for (const auto& hit : hits) {
        std::cout << "c1=" << hit.label << " distance_squared=" << hit.distance_squared << '\n';
    }
}
