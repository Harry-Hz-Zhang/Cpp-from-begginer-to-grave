#include <cstdint>
#include <iostream>

// 行的位置由段号和段内的偏移量共同确定。
struct RowId {
    std::uint32_t segment;
    std::uint32_t offset;
};

int main() {
    // 假设这一段的每个块能放 4 行。块号和块里的行号都从 0 开始。
    constexpr int rows_per_block = 4;
    constexpr int block = 2;
    constexpr int index = 1;

    // 前面两块占了 8 个位置，再向后走 1 个位置。
    RowId row{2, block * rows_per_block + index};
    std::cout << "segment=" << row.segment << " offset=" << row.offset << '\n';
}
