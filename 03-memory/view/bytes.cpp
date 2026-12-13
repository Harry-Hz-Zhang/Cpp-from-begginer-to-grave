#include <cstddef>
#include <iostream>
#include <string>

int main() {
    std::byte bytes[]{std::byte{65}, std::byte{0}, std::byte{66}};
    // 改用字符指针查看原始字节。真正复制内容的是下一行中的字符串构造函数。
    const char* start = reinterpret_cast<const char*>(bytes);
    std::string saved(start, sizeof(bytes));  // 传入长度，因此中间的零字节也会复制。
    std::cout << saved.size() << ' ' << (saved[1] == '\0') << '\n';
}
