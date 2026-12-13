// 这个示例回答：想把 1 左移 40 位，为什么不能直接写 1 << 40？
#include <cstdint>
#include <iostream>

int main() {
    // 字面量 1 的类型是 int，只有 32 位。左移 40 位超出了它的宽度，结果没有保证。
    // 先用花括号造出一个 64 位的 1，再移位，就有足够的位置。
    std::uint64_t bit = std::uint64_t{1} << 40;
    std::uint64_t same = 1ULL << 40;     // 后缀 ULL 也能让字面量变成 64 位无符号整数。
    std::uint64_t mask = 0xFF;           // 0x 开头是十六进制写法，FF 表示低 8 位全是 1，也就是 255。
    std::cout << bit << ' ' << (bit == same) << ' ' << mask << '\n';
}
