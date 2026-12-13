#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

int main() {
    // 只记录非零的位置和权重。每一组都已经按位置从小到大排好。
    using Term = std::pair<int, int>;
    const std::vector<Term> query{{1, 2}, {4, 3}};
    const std::vector<Term> row{{2, 7}, {4, 5}, {9, 1}};

    std::size_t i = 0, j = 0;
    int dot = 0;
    while (i < query.size() && j < row.size()) {
        if (query[i].first < row[j].first) {
            ++i;  // 查询里的位置太小，后面也不可能再和它配对。
        } else if (query[i].first > row[j].first) {
            ++j;
        } else {
            dot += query[i].second * row[j].second;
            ++i;
            ++j;
        }
    }
    std::cout << "只有位置 4 重合，内积是 " << dot << '\n';
    return dot == 15 ? 0 : 1;
}
