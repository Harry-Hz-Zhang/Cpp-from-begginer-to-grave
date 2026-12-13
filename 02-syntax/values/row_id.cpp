#include <cstdint>
#include <iostream>
#include <limits>

// 这两个名字表示同一种类型。uint32_t 是恰好占 32 位的无符号整数。
using RowId = std::uint32_t;

int main() {
    // digits 给出这种无符号整数有多少个二进制位。constexpr 表示编译时就能确定这个值。
    constexpr int bits = std::numeric_limits<RowId>::digits;
    RowId last{6};
    const auto next = last + 1u;  // 编译器推断结果类型。const 表示之后不能给 next 重新赋值。
    // 后缀 u 表示无符号整数。打印时仍然能看到普通的十进制数。
    std::cout << "row=" << next << " bits=" << bits << '\n';
}
