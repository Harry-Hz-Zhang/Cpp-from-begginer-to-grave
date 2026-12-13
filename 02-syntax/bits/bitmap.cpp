#include <iostream>

int main() {
    unsigned rows{0};          // 每一位记一行，最低位对应第 0 行。
    unsigned mask = 1u << 3;   // 把二进制的 1 向左挪三位，得到二进制的 1000。
    rows |= mask;              // 按位或把第 3 位置为 1。
    std::cout << rows << ' ';

    bool visible = (rows & mask) != 0;  // 按位与只保留第 3 位，看看它是不是 1。
    std::cout << visible << ' ';
    rows &= ~mask;             // 掩码取反后只有第 3 位是 0，按位与会清掉这一位。
    std::cout << rows << '\n';
}
