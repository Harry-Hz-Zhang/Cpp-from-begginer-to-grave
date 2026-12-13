#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    // 逐行扫描得到了真正的前五名。第二组是近似搜索返回的五个不同的行号。
    const std::vector<int> exact{7, 2, 8, 3, 1};
    const std::vector<int> found{2, 7, 8, 4, 1};

    int matches = 0;
    for (int id : found) {
        if (std::find(exact.begin(), exact.end(), id) != exact.end()) {
            ++matches;  // 行号出现过就算命中，名次不必完全相同。
        }
    }
    const double recall = static_cast<double>(matches) / static_cast<double>(exact.size());
    std::cout << "前五名的召回率是 " << recall * 100 << "%\n";
    return matches == 4 && recall == 0.8 ? 0 : 1;
}
