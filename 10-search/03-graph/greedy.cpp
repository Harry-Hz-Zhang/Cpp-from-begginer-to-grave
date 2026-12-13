#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    // 第 0 号点能直接走到 1 和 2。距离数组记录每个点离查询点有多远。
    const std::vector<std::vector<std::size_t>> neighbors{{1, 2}, {0}, {0, 3}, {2, 4}, {3}};
    const std::vector<int> distance{6, 3, 4, 1, 0};

    std::size_t current = 0;
    while (true) {
        std::size_t next = current;
        for (std::size_t id : neighbors[current]) {
            if (distance[id] < distance[next]) {
                next = id;
            }
        }
        if (next == current) {
            break;  // 身边没有更近的点了。
        }
        current = next;
    }
    // 第 4 号点更近，可惜我们已经放弃了通往它的第 2 号点。
    std::cout << "停在第 " << current << " 号点，距离是 " << distance[current] << '\n';
    return current == 1 ? 0 : 1;
}
