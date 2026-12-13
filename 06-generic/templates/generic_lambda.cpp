// 这个示例回答：lambda 的形参写成 auto，是什么意思？
#include <iostream>
#include <string>

int main() {
    // 形参类型写 auto，编译器生成的那个类里，operator() 就成了一个函数模板。
    auto show = [](const auto& value) { std::cout << value << ' '; };
    show(7);                      // 这次 auto 是 int。
    show(std::string{"cat"});     // 这次 auto 是 std::string。

    // auto 后面加省略号，形参就成了参数包，可以接任意多个、任意类型的实参。
    auto count = [](const auto&... items) { return sizeof...(items); };
    std::cout << count(1, 2.5, 'c') << '\n';
}
