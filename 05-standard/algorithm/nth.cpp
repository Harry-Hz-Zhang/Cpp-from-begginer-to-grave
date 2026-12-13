// 这个示例回答：只想知道「第三小的数是几」，最省事的办法是什么？
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::vector<int> distances{9, 4, 7, 1, 8};
    auto third = distances.begin() + 2;
    // 第 3 个位置会放上完整排序后本该在这里的数。
    // 它前面的数都不比它大，后面的数都不比它小，但两边各自内部不排序。
    std::nth_element(distances.begin(), third, distances.end());
    std::cout << *third << ' ';
    // 验证一下：前两个数里最大的那个也不超过它。
    std::cout << (*std::max_element(distances.begin(), third) <= *third) << '\n';
}
