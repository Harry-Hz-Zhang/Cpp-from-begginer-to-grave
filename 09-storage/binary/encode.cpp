#include <cstdint>
#include <iostream>

int main() {
    // 约定先写低位字节，再写高位字节。300 等于 1 个 256 加上 44。
    std::uint16_t id = 300;
    std::uint8_t low = id & 0xff;
    std::uint8_t high = id >> 8;

    // 把字节转成整数再输出，读者就能看到数字而非对应的字符。
    std::cout << "low=" << static_cast<int>(low)
              << " high=" << static_cast<int>(high) << '\n';
}
