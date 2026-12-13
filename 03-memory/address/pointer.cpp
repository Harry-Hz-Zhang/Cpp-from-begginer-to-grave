#include <iostream>

int main() {
    int row{7};
    int* address = &row;  // 声明中的 * 表示指针。表达式中的 & 取得 row 的地址。
    std::cout << &row << ' ' << address << '\n';

    *address = 9;         // 表达式中的 * 表示访问指针指向的对象。这次改的就是 row。
    std::cout << "row=" << row << '\n';
}
