// 本目录后几个示例共用的小型分层图。为了能在纸上验算，每个点只有一个整数坐标。
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

namespace small {

using Hit = std::pair<int, int>;  // 第一个数是到查询点的距离，第二个数是点的编号。

struct Graph {
    std::vector<int> points;                   // points[id] 是第 id 号点的坐标。
    std::vector<std::vector<int>> links;       // links[id] 是第 id 号点在这一层的邻居名单。
};

inline int distance(int a, int b) { return std::abs(a - b); }

// 在一层里搜索，最多保留 ef 个结果，按从近到远返回。trace 为真时打印每次展开了哪个点。
inline std::vector<Hit> search_layer(const Graph& graph, int query, const std::vector<int>& entries, std::size_t ef,
                                     bool trace = false) {
    std::priority_queue<Hit, std::vector<Hit>, std::greater<Hit>> candidates;  // 待展开的点，最近的先出队。
    std::priority_queue<Hit> best;                                             // 结果，队首是其中最远的。
    std::vector<bool> seen(graph.points.size(), false);

    // 一个点只有在结果还没满，或者不比结果里最远的那个更远时，才值得留下。
    auto offer = [&](int id) {
        const Hit hit{distance(graph.points[static_cast<std::size_t>(id)], query), id};
        if (best.size() < ef || hit.first <= best.top().first) {
            candidates.push(hit);
            best.push(hit);
            if (best.size() > ef) {
                best.pop();  // 结果超过 ef 个，淘汰最远的。
            }
        }
    };
    for (int id : entries) {
        seen[static_cast<std::size_t>(id)] = true;
        offer(id);
    }
    // 最近的待展开点已经比结果里最远的还远，就可以停了，不必把队列清空。
    while (!candidates.empty() && candidates.top().first <= best.top().first) {
        const int current = candidates.top().second;
        candidates.pop();
        if (trace) {
            std::cout << "  展开第 " << current << " 号点\n";
        }
        for (int id : graph.links[static_cast<std::size_t>(current)]) {
            if (!seen[static_cast<std::size_t>(id)]) {
                seen[static_cast<std::size_t>(id)] = true;
                offer(id);
            }
        }
    }
    std::vector<Hit> result;
    for (; !best.empty(); best.pop()) {
        result.push_back(best.top());
    }
    std::reverse(result.begin(), result.end());
    return result;
}

// 邻居裁剪：候选按从近到远排好。一个候选只有在「离新点」比「离任何已选邻居」都近时才留下。
inline std::vector<int> select(const Graph& graph, const std::vector<Hit>& sorted, std::size_t limit) {
    std::vector<int> selected;
    for (const auto& [to_new, id] : sorted) {
        const bool spread = std::all_of(selected.begin(), selected.end(), [&](int other) {
            return to_new < distance(graph.points[static_cast<std::size_t>(id)], graph.points[static_cast<std::size_t>(other)]);
        });
        if (spread) {
            selected.push_back(id);
            if (selected.size() == limit) {
                break;
            }
        }
    }
    return selected;
}

}  // namespace small
