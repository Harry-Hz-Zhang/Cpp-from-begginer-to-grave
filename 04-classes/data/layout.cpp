#include <cstddef>
#include <cstdint>
#include <iostream>

struct Header {
    char tag;
    std::uint32_t rows;
};

int main() {
    // offsetof 给出从对象起点到指定成员之间的字节数。
    std::cout << "offset=" << offsetof(Header, rows);
    std::cout << " alignment=" << alignof(Header);
    std::cout << " bytes=" << sizeof(Header) << '\n';
}
