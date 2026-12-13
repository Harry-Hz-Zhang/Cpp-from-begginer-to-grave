#include <iostream>
#include <iterator>

int main() {
    float row[]{2, 4, 6};
    // 整个数组占用的字节数除以一个元素占用的字节数，就是元素个数。
    std::cout << sizeof(row) / sizeof(row[0]) << ' ' << std::size(row) << ' ';
    const float* begin = row;
    const float* last = &row[2];
    std::cout << last - begin << '\n';  // 同一数组中的指针相减，得到相隔的元素个数。
}
