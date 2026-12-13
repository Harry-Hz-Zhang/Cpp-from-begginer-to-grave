// 这个示例回答：往分层图里插入一个新点，从定层数到连好边，完整地要走哪几步？
#include <iostream>

#include "small_hnsw.h"

constexpr std::size_t m = 2;                // 上层每个点最多 2 个邻居，第 0 层最多 2 * m 个。
constexpr std::size_t ef_construction = 4;  // 建图时每层保留几个候选。

std::vector<small::Graph> layers(2);  // layers[0] 是第 0 层，layers[1] 是第 1 层。
int entry = -1;                       // 入口点：搜索从它开始。它总是层数最高的那个点。
int top = -1;                         // 入口点的最高层。

std::size_t limit(std::size_t layer) { return layer == 0 ? 2 * m : m; }

// 让 from 也连向 to。名单超过上限时，把旧邻居和 to 放在一起重新裁剪。
void link_back(small::Graph& graph, int from, int to, std::size_t max) {
    auto& list = graph.links[static_cast<std::size_t>(from)];
    list.push_back(to);
    if (list.size() > max) {
        const int here = graph.points[static_cast<std::size_t>(from)];
        std::vector<small::Hit> sorted;
        for (int id : list) {
            sorted.emplace_back(small::distance(here, graph.points[static_cast<std::size_t>(id)]), id);
        }
        std::sort(sorted.begin(), sorted.end());
        list = small::select(graph, sorted, max);
    }
}

void insert(int coordinate, int level) {
    const int id = static_cast<int>(layers[0].points.size());
    for (auto& graph : layers) {  // 每一层都给新点留出坐标和一份空名单，高层用不到的就空着。
        graph.points.push_back(coordinate);
        graph.links.emplace_back();
    }
    if (entry >= 0) {
        std::vector<int> entries{entry};
        for (int layer = top; layer >= 0; --layer) {
            auto& graph = layers[static_cast<std::size_t>(layer)];
            const bool connect = layer <= level;  // 比新点的层数还高的层只负责带路，不连边。
            const auto found = small::search_layer(graph, coordinate, entries, connect ? ef_construction : 1);
            if (connect) {
                graph.links[static_cast<std::size_t>(id)] = small::select(graph, found, m);
                for (int neighbor : graph.links[static_cast<std::size_t>(id)]) {
                    link_back(graph, neighbor, id, limit(static_cast<std::size_t>(layer)));
                }
            }
            entries.clear();
            for (const auto& hit : found) {
                entries.push_back(hit.second);  // 这一层找到的点，就是下一层的出发点。
            }
        }
    }
    if (level > top) {  // 新点比入口点还高，它就成为新的入口点。
        entry = id;
        top = level;
    }
}

void print(const char* title) {
    std::cout << title << "：入口是坐标 " << layers[0].points[static_cast<std::size_t>(entry)] << '\n';
    for (std::size_t layer = layers.size(); layer-- > 0;) {
        std::cout << "  第 " << layer << " 层";
        for (std::size_t id = 0; id < layers[layer].points.size(); ++id) {
            if (layers[layer].links[id].empty()) {
                continue;
            }
            std::cout << "  " << layers[layer].points[id] << ":";
            for (int neighbor : layers[layer].links[id]) {
                std::cout << ' ' << layers[layer].points[static_cast<std::size_t>(neighbor)];
            }
        }
        std::cout << '\n';
    }
}

int main() {
    // 八个点的坐标和各自的最高层。层数本来是随机抽的（见 level.cpp），这里写死是为了能在纸上验算。
    const int coordinates[]{0, 10, -10, 5, -5, 2, 7, 3};
    const int levels[]{0, 0, 0, 1, 0, 0, 1, 0};
    // 标题不为空的那几步，插入之后把整张图打印出来。
    const char* titles[]{"", "", "插入 0、10、-10 之后", "插入 5 之后", "", "插入 -5、2 之后", "", "插入 7、3 之后"};
    for (std::size_t i = 0; i < 8; ++i) {
        insert(coordinates[i], levels[i]);
        if (titles[i][0] != '\0') {
            print(titles[i]);
        }
    }

    // 查询也是同样的走法：上层只留 1 个点带路，到第 0 层再放宽到 ef 个。
    const int start = small::search_layer(layers[1], 4, {entry}, 1).front().second;
    const auto found = small::search_layer(layers[0], 4, {start}, 2);
    std::cout << "查询坐标 4：最近的两个点是坐标 " << layers[0].points[static_cast<std::size_t>(found[0].second)] << " 和 "
              << layers[0].points[static_cast<std::size_t>(found[1].second)] << '\n';
}
