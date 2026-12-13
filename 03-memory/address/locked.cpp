#include <iostream>

int main() {
    int row{7};
    // 星号左侧的 const 限制通过指针写入，右侧的 const 限制指针换地址。
    const int* const fixed = &row;
    std::cout << *fixed << ' ';
    row = 9;     // row 自己仍然可以修改。
    std::cout << *fixed << '\n';
}
