#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    // 假设两个位置分别是“钢琴”和“小提琴”的权重。
    const std::vector<float> query{2, 1};
    const std::vector<float> article{3, 4};

    // 内积把对应位置的数相乘，再把每一项的贡献加起来。
    float score = 0;
    for (std::size_t i = 0; i < query.size(); ++i) {
        score += query[i] * article[i];
    }
    std::cout << "这篇文章的内积是 " << score << '\n';
    return score == 10 ? 0 : 1;
}
