#include <iostream>
#include <queue>
#include <utility>
#include <vector>

int main() {
    // 每对数依次记录距离和行号。距离一样时，行号较小的排在前面。
    using Hit = std::pair<int, int>;
    const std::vector<Hit> hits{{9, 0}, {4, 1}, {1, 2}, {4, 3}};
    std::priority_queue<Hit> best;

    // 队首恰好是最差的一条。每次超过两条，就把它淘汰。
    for (const auto& hit : hits) {
        best.push(hit);
        if (best.size() > 2) {
            std::cout << "淘汰第 " << best.top().second << " 号行\n";
            best.pop();
        }
    }

    // 先取出来的是第二名，再取出来的才是第一名。
    const int second = best.top().second;
    best.pop();
    const int first = best.top().second;
    std::cout << "第一名和第二名的行号是 " << first << " 和 " << second << '\n';
    return first == 2 && second == 1 ? 0 : 1;
}
