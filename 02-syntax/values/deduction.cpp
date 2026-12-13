#include <iostream>

int main() {
    auto rows = 3;             // 编译器根据 3 推断出 int。
    auto average = 3.0;        // 没有 f 后缀的小数字面量是 double。
    rows += 1 / 2;             // 右边的整数除法先得出 0。
    average += 1.0 / 2;        // 右边有一个 double，除法得出 0.5。
    std::cout << rows << ' ' << average << '\n';
}
