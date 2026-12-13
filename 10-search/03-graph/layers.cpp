#include <cstddef>
#include <iostream>
#include <vector>

// 在一层里反复寻找离目标更近的邻居。每个点到目标的距离已经算好。
std::size_t walk(const std::vector<std::vector<std::size_t>>& links, const std::vector<int>& distance, std::size_t start) {
    std::size_t current = start;
    while (true) {
        std::size_t next = current;
        for (std::size_t id : links[current]) {
            if (distance[id] < distance[next]) {
                next = id;
            }
        }
        if (next == current) {
            return current;
        }
        current = next;
    }
}

int main() {
    // 上层只有 0 和 3 两个点有连线。下层把五个点按顺序连起来。
    const std::vector<std::vector<std::size_t>> upper{{3}, {}, {}, {0}, {}};
    const std::vector<std::vector<std::size_t>> lower{{1}, {0, 2}, {1, 3}, {2, 4}, {3}};
    const std::vector<int> distance{4, 3, 2, 1, 0};

    const std::size_t entry = walk(upper, distance, 0);
    const std::size_t best = walk(lower, distance, entry);
    std::cout << "上层选中 " << entry << "，下层找到 " << best << '\n';
    return entry == 3 && best == 4 ? 0 : 1;
}
