#include <iostream>
#include <string>

int main() {
    char raw[]{"AB"};        // 数组保存 'A'、'B' 和结尾的零字符。
    std::string word{"AB"};
    std::cout << word.size() << ' ';      // 文字内容有两个字符。
    std::cout << sizeof(raw) << ' ';      // 整个字符数组占三个字节。
    std::cout << (raw[2] == '\0') << '\n';
}
