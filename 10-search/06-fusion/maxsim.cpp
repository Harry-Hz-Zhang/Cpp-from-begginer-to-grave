#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    // 一次查询有两个向量，一篇文章有三个向量。每行保存一组已经算好的内积。
    const std::vector<std::vector<int>> scores{{2, 5, 1}, {3, 0, 4}};

    int sum = 0;
    for (const auto& row : scores) {
        const auto best = std::max_element(row.begin(), row.end());
        sum += *best;  // 只取这一个查询向量找到的最高分。
    }
    std::cout << "文档总分是 " << sum << '\n';
    return sum == 9 ? 0 : 1;
}
