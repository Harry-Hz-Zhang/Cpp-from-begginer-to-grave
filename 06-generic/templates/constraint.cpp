#include <concepts>
#include <iostream>

// 行号只接受整数，T 可以是 int，也可以是无符号整数。
template<std::integral T>
T next_row(T id) {
    return id + 1;
}

int main() {
    std::cout << next_row(3) << '\n';
}
