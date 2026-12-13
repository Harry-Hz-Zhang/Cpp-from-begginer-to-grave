#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

int main() {
    // 输入固定采用“c1 < 整数”这一种写法，变化的只有上限。
    std::istringstream text{"c1 < 7"};
    std::string column;
    char symbol;
    int limit;
    text >> column >> symbol >> limit;

    std::vector<int> labels{2, 4, 6, 8};
    // 筛选要求“保留小于上限的值”，因此删除条件刚好相反。
    auto removed = std::erase_if(labels, [limit](int value) { return value >= limit; });
    std::cout << column << ' ' << symbol << ' ' << limit << " removed=" << removed << '\n';
    for (int label : labels) std::cout << label << '\n';
}
