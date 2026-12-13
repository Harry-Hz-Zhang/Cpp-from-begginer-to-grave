#include <iostream>

int main() {
    int first{7};
    int second{12};
    int* a = &first;
    int* b = a;         // b 保存相同的地址。现在两个指针都能找到 first。
    *b = 9;             // 通过 b 改的是 first。
    b = &second;        // 这次改的是 b 自己保存的地址。a 仍指向 first。
    std::cout << *a << ' ' << *b << ' ' << first << '\n';
}
