#include <cstddef>
#include <iostream>
#include <span>

int main() {
    float table[]{1, 2, 3, 4, 5, 6};
    std::span<const float> all{table};
    // size_t 是常用来表示大小和下标的无符号整数类型。
    constexpr std::size_t dimension{3};
    std::size_t row_id{1};
    // 跳过前面 row_id 行，再取一行。长度按元素个数计算。
    auto row = all.subspan(row_id * dimension, dimension);
    for (float x : row) {
        std::cout << x << ' ';
    }
    std::cout << '\n';
}
