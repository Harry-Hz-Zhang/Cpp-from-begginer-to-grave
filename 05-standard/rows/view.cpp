#include <iostream>
#include <string>
#include <string_view>

int main() {
    std::string name = "title";
    std::string copy = name;
    std::string_view view = name;
    name[0] = 'T';  // 只改一个字符，地址没变。
    std::cout << copy << ' ' << view << '\n';
}
