#include <iostream>

int main() {
    int first{7};
    int second{12};
    int* current = &first;      // 这里存整数的地址。
    int** slot = &current;      // 这里存指针变量 current 的地址。
    std::cout << **slot << ' '; // 先找到 current，再找到 first。
    *slot = &second;            // 对 *slot 赋值，就是给 current 赋值。
    std::cout << *current << '\n';
}
