#include <iostream>
#include <string>
#include <variant>

int main() {
    using Cell = std::variant<int, std::string>;
    auto print = [](const auto& value) { std::cout << value << ' '; };
    Cell cell = 7;
    std::visit(print, cell);
    cell = std::string{"cat"}; // 原来的整数被字符串替换。
    std::visit(print, cell);
    std::cout << '\n';
}
