#include <cstdint>
#include <iostream>

int main() {
    std::uint64_t segment{2};
    std::uint32_t offset{7};
    // 先在 64 位整数上左移 32 位，给低位的段内行号留出位置。
    std::uint64_t packed = (segment << 32) | offset;

    auto high = packed >> 32;                       // 把高 32 位移回低位。
    auto low = static_cast<std::uint32_t>(packed);  // 转成无符号 32 位整数，只保留低 32 位。
    std::cout << high << ' ' << low << '\n';
}
