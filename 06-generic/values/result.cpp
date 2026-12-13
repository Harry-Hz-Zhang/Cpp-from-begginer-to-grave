// 这个示例回答：函数怎样「要么返回结果，要么返回出错原因」？（std::expected 的原理）
#include <iostream>
#include <string>
#include <variant>

struct Error {
    std::string message;
};

// 用 variant 表达二选一：成功时装着 int，失败时装着 Error。
using ParseResult = std::variant<int, Error>;

ParseResult parse_dim(const std::string& text) {
    if (text.empty()) return Error{"empty text"};
    return std::stoi(text);
}

int main() {
    for (const char* text : {"768", ""}) {
        ParseResult result = parse_dim(text);
        if (const int* dim = std::get_if<int>(&result)) {
            std::cout << "dim=" << *dim << ' ';
        } else {
            std::cout << "error=" << std::get<Error>(result).message << '\n';
        }
    }
}
