#include <iostream>

int main() {
    int first{7};
    int second{12};
    const int& view = first;       // 通过 view 只能读 first。
    const int* cursor = &first;    // 通过 cursor 也只能读，但指针可以改指向。
    int* const fixed = &first;     // 这里固定的是地址，仍可以改 first。
    std::cout << view << ' ';
    *fixed = 8;
    std::cout << view << '\n';

    std::cout << "first=" << *cursor << '\n';
    cursor = &second;
    std::cout << "second=" << *cursor << '\n';
    cursor = nullptr;              // 现在它不指向任何对象，不能再用 *cursor 取值。
}
