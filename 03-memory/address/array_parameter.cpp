#include <cstddef>
#include <iostream>
#include <iterator>

// 函数形参中的 values[] 在这里等价于 const int* values。
int sum(const int values[], std::size_t count) {
    int total{0};
    for (std::size_t i = 0; i < count; ++i) {
        total += values[i];
    }
    return total;
}

int main() {
    int row[]{2, 4, 9};
    std::cout << sum(row, 2) << ' ' << sum(row, std::size(row)) << '\n';
}
