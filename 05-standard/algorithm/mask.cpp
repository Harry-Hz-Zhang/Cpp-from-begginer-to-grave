#include <cstdint>
#include <iostream>

int main() {
    std::uint32_t mask = 0;
    mask |= 1u << 1;  // 把 1 左移一位，用按位或把这一位点亮。
    mask |= 1u << 3;
    bool visible = (mask & (1u << 3)) != 0;  // 按位与只留下第 3 位。
    std::cout << mask << ' ' << visible << '\n';
}
