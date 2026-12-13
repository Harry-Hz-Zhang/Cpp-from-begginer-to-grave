#include <cstddef>
#include <functional>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

int main() {
    const std::vector<std::vector<std::size_t>> neighbors{{1, 2}, {0}, {0, 3}, {2, 4}, {3}};
    const std::vector<int> distance{6, 3, 4, 1, 0};
    using Hit = std::pair<int, std::size_t>;  // 每项保存距离和点的编号。
    std::priority_queue<Hit, std::vector<Hit>, std::greater<Hit>> pending;
    std::vector<bool> seen(distance.size(), false);
    pending.emplace(distance[0], 0);
    seen[0] = true;

    std::size_t best = 0;
    while (!pending.empty()) {
        const std::size_t current = pending.top().second;  // 优先探索距离小的点。
        pending.pop();
        std::cout << "访问第 " << current << " 号点\n";
        if (distance[current] < distance[best]) {
            best = current;
        }
        for (std::size_t id : neighbors[current]) {
            if (!seen[id]) {
                seen[id] = true;
                pending.emplace(distance[id], id);  // 暂时走不到的分支也保留下来。
            }
        }
    }
    return best == 4 ? 0 : 1;
}
