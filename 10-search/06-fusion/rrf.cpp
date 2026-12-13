#include <algorithm>
#include <cstddef>
#include <iostream>
#include <map>
#include <vector>

int main() {
    // 两组检索分别给出自己的前两名。字母代表文章名。
    const std::vector<std::vector<char>> rankings{{'A', 'B'}, {'C', 'B'}};
    std::map<char, double> scores;

    for (const auto& list : rankings) {
        for (std::size_t i = 0; i < list.size(); ++i) {
            const auto rank = i + 1;  // 下标从 0 开始，名次从 1 开始。
            scores[list[i]] += 1.0 / static_cast<double>(60 + rank);
        }
    }
    // B 两次排第二，累计得到两份六十二分之一。
    const auto best = std::max_element(scores.begin(), scores.end(), [](const auto& a, const auto& b) {
        return a.second < b.second;
    });
    std::cout << "合并后的第一名是 " << best->first << "，得分为 " << best->second << '\n';
    return best->first == 'B' ? 0 : 1;
}
