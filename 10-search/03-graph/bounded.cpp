// 这个示例回答：搜索时最多保留 ef 个结果，ef 取 1 和取 2 为什么会得到不同的答案？
#include <iostream>

#include "small_hnsw.h"

int main() {
    // 和 greedy.cpp、frontier.cpp 是同一张图。查询点在坐标 0，所以坐标就是到查询点的距离。
    const small::Graph graph{{6, 3, 4, 1, 0}, {{1, 2}, {0}, {0, 3}, {2, 4}, {3}}};

    for (std::size_t ef : {1U, 2U}) {
        std::cout << "ef=" << ef << '\n';
        const auto found = small::search_layer(graph, 0, {0}, ef, true);
        std::cout << "  最近的是第 " << found.front().second << " 号点，距离 " << found.front().first << '\n';
    }
}
