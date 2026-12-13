// 这个示例故意写错，它回答：函数返回局部变量的地址以后，调用方还能用这个地址吗？
#include <iostream>

int* create_row() {
    int local{7};
    return &local;   // local 在函数返回时销毁，带出去的地址随即失效。
}

int main() {
    int* row = create_row();
    std::cout << *row << '\n';
}
