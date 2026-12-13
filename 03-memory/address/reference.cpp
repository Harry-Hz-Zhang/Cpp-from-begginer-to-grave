#include <iostream>

// void 表示函数不返回值。这里先复制实参，函数只改副本。
void increment_copy(int row) {
    ++row;
    std::cout << "copy=" << row << '\n';
}

// 声明里的 & 表示引用。row 成了调用方变量的另一个名字。
void increment_original(int& row) {
    ++row;
}

int main() {
    int id{7};
    increment_copy(id);
    std::cout << id << ' ';
    increment_original(id);
    std::cout << id << '\n';
}
