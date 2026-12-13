#include <iostream>

int main() {
    int table[2][3]{{1, 2, 3}, {4, 5, 6}};
    int sums[2]{};   // 每一行都有独立的总和，初值都是 0。

    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            sums[row] += table[row][col];  // 先选择一行，再选择其中一个数。
        }
    }
    std::cout << sums[0] << ' ' << sums[1] << '\n';
}
