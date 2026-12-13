#include <iostream>
#include <string>
#include <variant>

using Cell = std::variant<int, std::string>;

int main() {
    Cell value = 7;
    // 已知当前装的是整数，直接读出它。
    std::cout << std::get<int>(value) << '\n';
    value = std::string{"cat"};
    // 这次内容换了。询问它是否仍是整数，只得到一次真假判断。
    std::cout << std::holds_alternative<int>(value) << '\n';
    std::cout << std::get<std::string>(value) << '\n';
}
