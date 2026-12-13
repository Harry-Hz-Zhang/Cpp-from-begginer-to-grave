#include <iostream>

int main() {
    int row{7};
    int& alias = row;
    auto copy = alias;       // 普通 auto 声明在这里创建一份整数副本。
    auto& same = alias;      // auto 后面的 & 要求绑定到原对象。
    std::cout << row << ' ';

    ++copy;
    same += 2;
    std::cout << copy << ' ' << row << '\n';
}
