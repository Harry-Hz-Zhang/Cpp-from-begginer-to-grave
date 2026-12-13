#include <iostream>

int main() {
    int row{7};
    const void* address = &row;   // 只保留一个地址，指针类型不再说明它指向的是整数。
    // 这里知道原对象是 int，且仍然存活，所以可以转回只读整数指针。
    const int* typed = static_cast<const int*>(address);
    std::cout << *typed << '\n';
}
