#include <cstdint>
#include <iostream>

// 游标记录下一个要读的字节。引用让调用者也能看到它向后移动。
std::uint16_t read_id(const std::uint8_t*& cursor) {
    int low = *cursor;
    ++cursor;
    int high = *cursor;
    ++cursor;
    return static_cast<std::uint16_t>(high * 256 + low);
}

int main() {
    // 每两个字节表示一个编号，低位字节排在前面。
    const std::uint8_t data[]{44, 1, 6, 0};
    const std::uint8_t* next = data;
    auto first = read_id(next);
    auto second = read_id(next);
    std::cout << "rows=" << first << ' ' << second << " bytes=" << next - data << '\n';
}
