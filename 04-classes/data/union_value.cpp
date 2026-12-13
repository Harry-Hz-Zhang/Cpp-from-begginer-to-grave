#include <iostream>

union Cell {
    int row;
    float distance;
};

int main() {
    Cell value{.row = 7};       // 现在有效的成员是 row。
    std::cout << value.row << ' ';
    value.distance = 1.5f;      // 写入另一个基础类型成员后，原来的 row 不再有效。
    std::cout << value.distance << '\n';
}
