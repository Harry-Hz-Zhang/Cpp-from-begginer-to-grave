#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    const std::vector<int> years{2021, 2024, 2025, 2026};
    const std::vector<bool> deleted{false, true, false, false};
    // 当前只发布了前三行，所以第 3 号行即使已经写入，也不能参与查询。
    const std::size_t published = 3;

    std::vector<std::size_t> visible;
    for (std::size_t id = 0; id < published; ++id) {
        if (!deleted[id] && years[id] >= 2024) {
            visible.push_back(id);
            std::cout << "第 " << id << " 号行可以参与打分。\n";
        }
    }
    return visible == std::vector<std::size_t>{2} ? 0 : 1;
}
