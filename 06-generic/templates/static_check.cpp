// 这个示例回答：怎样让编译器在编译时替我检查「这个类型能不能整块写进文件」？
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>

struct Header {
    std::uint32_t magic;
    std::uint32_t rows;
};
// 条件不成立时编译失败，并显示后面的文字。它不产生任何运行时的代码。
static_assert(sizeof(Header) == 8, "Header must be exactly 8 bytes");

template<class T>
std::size_t byte_size(const T&) {
    // is_trivially_copyable_v 问：这个类型可以逐字节复制吗？含指针成员的 std::string 不行。
    static_assert(std::is_trivially_copyable_v<T>, "T must be plain bytes");
    return sizeof(T);
}

int main() {
    std::cout << byte_size(Header{}) << ' ' << std::is_trivially_copyable_v<std::string> << '\n';
}
