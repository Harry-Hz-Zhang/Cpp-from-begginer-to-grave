#include <cstdint>
#include <iostream>

int main() {
    // 故意只留 8 位，方便看清无符号整数能存的范围。
    std::uint8_t row{0};
    --row;   // 把 -1 转回 8 位无符号整数时，得到 255。
    std::cout << static_cast<int>(row) << ' ';
    ++row;   // 255 加一再存回原变量，结果又是 0。
    std::cout << static_cast<int>(row) << '\n';
}
