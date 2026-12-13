#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

int main() {
    // 两组的中心分别是 0 和 10。每组存放离自己中心更近的点。
    const std::vector<int> centers{0, 10};
    const std::vector<std::vector<int>> groups{{-1, 1}, {6, 14}};
    const int query = 4;

    // 把中心离查询点近的组排在前面。
    std::vector<std::size_t> order{0, 1};
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return std::abs(centers[a] - query) < std::abs(centers[b] - query);
    });

    // 每多查一组，保留目前找到的最近点。
    int best = groups[order[0]][0];
    std::vector<int> results;
    for (std::size_t nprobe = 1; nprobe <= 2; ++nprobe) {
        for (int value : groups[order[nprobe - 1]]) {
            if (std::abs(value - query) < std::abs(best - query)) {
                best = value;
            }
        }
        results.push_back(best);
        std::cout << "查了 " << nprobe << " 组，最近点是 " << best << '\n';
    }
    return results == std::vector<int>{1, 6} ? 0 : 1;
}
