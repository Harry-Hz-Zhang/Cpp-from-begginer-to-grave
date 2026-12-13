// 这个示例回答：不确定 variant 里装的是哪种类型时，怎样安全地取值？
#include <iostream>
#include <string>
#include <variant>

int main() {
    std::variant<int, std::string> cell = std::string{"cat"};

    // get_if 接收 variant 的地址。类型对得上就返回指向里面那个值的指针，对不上返回空指针。
    if (const auto* text = std::get_if<std::string>(&cell)) {
        std::cout << *text << ' ';
    }
    if (const auto* number = std::get_if<int>(&cell)) {
        std::cout << *number << ' ';
    } else {
        std::cout << "not int ";
    }
    std::cout << cell.index() << '\n';   // index() 报告当前装的是尖括号里的第几种，从 0 开始数。
}
