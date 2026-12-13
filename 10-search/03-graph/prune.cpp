// 这个示例回答：给新点挑邻居时，为什么不直接留下最近的两个？
#include <iostream>

#include "small_hnsw.h"

int main() {
    // 新点在坐标 0。三个候选的坐标是 1、2、-3，已经按离新点从近到远排好。
    const small::Graph graph{{1, 2, -3}, {}};
    const std::vector<small::Hit> sorted{{1, 0}, {2, 1}, {3, 2}};

    std::cout << "只按远近取两个：坐标 " << graph.points[0] << " 和 " << graph.points[1] << '\n';

    // 裁剪规则会放弃坐标 2：它离已选的坐标 1 只有 1，比它离新点的 2 更近，走坐标 1 就能到它。
    const auto kept = small::select(graph, sorted, 2);
    std::cout << "按裁剪规则取两个：坐标 " << graph.points[static_cast<std::size_t>(kept[0])] << " 和 "
              << graph.points[static_cast<std::size_t>(kept[1])] << '\n';
}
