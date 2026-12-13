// 这个示例回答：通用模板对某一种类型不合适时，怎样给它单独写一个版本？
#include <iostream>
#include <string>

// 通用版本：大多数类型直接报告自己占几个字节。
template<class T>
struct Width {
    static int bytes(const T&) { return static_cast<int>(sizeof(T)); }
};

// 全特化：尖括号留空，类名后面写明这是专门给 std::string 准备的版本。
template<>
struct Width<std::string> {
    static int bytes(const std::string& text) { return static_cast<int>(text.size()); }
};

int main() {
    // 编译器先看有没有为这个类型准备的特化，有就用特化，没有才用通用版本。
    std::cout << Width<int>::bytes(7) << ' ' << Width<std::string>::bytes("cat") << '\n';
}
