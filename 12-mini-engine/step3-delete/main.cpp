// 第 3 步的演示：先把最近的那一行放在一个错误的位置，再用更新和删除把数据改回四行原样。
#include "table.h"

#include <iomanip>
#include <iostream>

void show(const char* title, const step3::Table& table, int upper_bound) {
    std::cout << title << " rows=" << table.rows() << " live=" << table.live() << '\n';
    for (const auto& hit : table.nearest({0.3F, 0.3F, 0.2F, 0.2F}, upper_bound, 2)) {
        std::cout << "c1=" << hit.label << " distance_squared=" << hit.distance_squared << '\n';
    }
}

int main() {
    std::cout << std::fixed << std::setprecision(2);
    step3::Table table;
    // 主键是 1 到 4。主键 3 那一行的坐标先故意写错，主键 5 是一行多余的数据。
    table.insert(1, 2, {0.1F, 0.2F, 0.3F, -0.2F});
    table.insert(2, 4, {0.2F, 0.1F, 0.3F, 0.4F});
    table.insert(3, 6, {9.0F, 9.0F, 9.0F, 9.0F});
    table.insert(4, 8, {0.4F, 0.3F, 0.2F, 0.1F});
    table.insert(5, 5, {0.3F, 0.3F, 0.2F, 0.2F});
    show("before:", table, 7);

    table.upsert(3, 6, {0.3F, 0.2F, 0.1F, 0.4F});  // 更新：追加第 5 号行，给第 2 号行打标记。
    table.erase(5);                                 // 删除：只给第 4 号行打标记。
    show("after:", table, 7);
}
