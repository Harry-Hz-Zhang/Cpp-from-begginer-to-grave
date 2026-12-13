#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    // 两行的第一维都是 127，因此量化步长都是 1。这里只比较第二维。
    const std::vector<float> second{2.4F, 2.1F};
    const float query = 2.0F;
    std::vector<std::size_t> candidates{0, 1};

    // 两行的第二维都会被舍入成 2，粗排无法区分它们。
    for (std::size_t id : candidates) {
        std::cout << "第 " << id << " 号行的粗略距离是 " << std::abs(std::round(second[id]) - query) << '\n';
    }
    // 再用原始小数排序。距离约为 0.1 的第 1 号行排到前面。
    std::sort(candidates.begin(), candidates.end(), [&](std::size_t a, std::size_t b) {
        return std::abs(second[a] - query) < std::abs(second[b] - query);
    });
    std::cout << "重排后第一名是第 " << candidates.front() << " 号行。\n";
    return candidates.front() == 1 ? 0 : 1;
}
