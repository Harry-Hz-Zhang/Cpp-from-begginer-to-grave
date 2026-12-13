#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

int main() {
    // 按词查行号的表叫倒排表。每个词后面列出行号和该词在这一行的权重。
    using Posting = std::pair<int, int>;
    const std::map<std::string, std::vector<Posting>> index{
        {"钢琴", {{0, 3}, {2, 1}}},
        {"和弦", {{1, 1}, {2, 4}}}
    };
    const std::map<std::string, int> query{{"钢琴", 2}, {"和弦", 1}};

    std::map<int, int> scores;
    for (const auto& [word, weight] : query) {
        for (const auto& [id, value] : index.at(word)) {
            scores[id] += weight * value;  // 首次遇到这个行号时，分数从 0 开始。
        }
    }
    for (const auto& [id, score] : scores) {
        std::cout << "第 " << id << " 号行得 " << score << " 分。\n";
    }
    return scores == std::map<int, int>{{0, 6}, {1, 1}, {2, 6}} ? 0 : 1;
}
