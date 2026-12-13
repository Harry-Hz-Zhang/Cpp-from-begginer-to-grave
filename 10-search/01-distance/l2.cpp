#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    // 两个点各有两个坐标。同一位置的数才能相减。
    const std::vector<float> a{1, 2};
    const std::vector<float> b{4, 6};

    float sum = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const float diff = a[i] - b[i];
        sum += diff * diff;
        std::cout << "第 " << i + 1 << " 维累加后是 " << sum << '\n';
    }

    // 真正的直线距离是 5。只比远近时，直接比较平方和 25 也可以。
    return sum == 25 ? 0 : 1;
}
