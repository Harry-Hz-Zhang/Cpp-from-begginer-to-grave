#include <array>
#include <iostream>
#include <vector>

int main() {
    // 每行固定有三个浮点数。外层 vector 可以继续添加行。
    using Row = std::array<float, 3>;
    std::vector<Row> rows{{1, 2, 3}};
    rows.push_back({4, 5, 6});

    // 第一个下标选行，第二个下标选坐标。两者都从 0 开始。
    std::cout << rows[0].size() << ' ' << rows.size() << ' ' << rows[1][0] << '\n';
}
