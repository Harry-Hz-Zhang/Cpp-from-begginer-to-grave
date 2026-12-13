#include <array>
#include <iostream>

int main() {
    // 一列只存编号，另一列只存分数。同一个下标对应同一行。
    std::array<int, 4> ids{2, 4, 6, 8};
    std::array<int, 4> scores{1, 3, 5, 7};

    // 只统计分数达标的人数时，循环不需要读取编号列。
    int count = 0;
    for (int score : scores) {
        if (score >= 3) {
            ++count;
        }
    }
    std::cout << "id=" << ids[2] << " kept=" << count << '\n';
}
