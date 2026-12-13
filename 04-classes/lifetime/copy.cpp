#include <iostream>

struct Hit {
    int row;
};

int main() {
    Hit original{7};
    Hit copy = original;    // copy 在这一行出生，调用拷贝构造函数。
    Hit existing{0};
    existing = original;    // existing 早已存在，这里调用拷贝赋值运算符。

    ++copy.row;
    existing.row += 2;
    std::cout << original.row << ' ' << copy.row << ' ' << existing.row << '\n';
}
