#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    // 这里每行只有一个坐标。我们要找出离 4 最近的那一行。
    const std::vector<int> rows{0, 6, 3, 9};
    const int query = 4;
    auto distance = [&](std::size_t id) {
        const int diff = rows[id] - query;
        return diff * diff;
    };

    // 先选第 0 行，再逐行比较。只有发现更近的点才换人。
    std::size_t best = 0;
    for (std::size_t id = 1; id < rows.size(); ++id) {
        if (distance(id) < distance(best)) {
            best = id;
        }
    }
    std::cout << "最近的是第 " << best << " 号行，坐标是 " << rows[best] << '\n';
    return best == 2 ? 0 : 1;
}
