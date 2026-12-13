#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    // 记录按行号从小到大排列。
    std::vector<int> ids{2, 4, 6, 8};
    for (int target : {4, 5, 9}) {
        auto pos = std::lower_bound(ids.begin(), ids.end(), target);
        std::cout << "from=" << target << ' ';
        if (pos == ids.end()) {
            std::cout << "end\n"; // 目标超过所有行号时，没有下一行。
        } else {
            std::cout << "next=" << *pos << '\n';
        }
    }
}
