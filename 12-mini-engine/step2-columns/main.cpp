// 第 2 步的演示：数据和查询与第 1 步完全相同，答案也应当完全相同。
#include "table.h"

#include <iomanip>
#include <iostream>

int main() {
    step2::Table table;
    table.add(2, {0.1F, 0.2F, 0.3F, -0.2F});
    table.add(4, {0.2F, 0.1F, 0.3F, 0.4F});
    table.add(6, {0.3F, 0.2F, 0.1F, 0.4F});
    table.add(8, {0.4F, 0.3F, 0.2F, 0.1F});

    const auto hits = table.nearest({0.3F, 0.3F, 0.2F, 0.2F}, 7, 2);
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& hit : hits) {
        std::cout << "c1=" << hit.label << " distance_squared=" << hit.distance_squared << '\n';
    }
}
