#include <iostream>

// 每次调用都可以传不同数量的整数。
template<class... Values>
void sum(Values... values) {
    std::cout << "count=" << sizeof...(values);
    std::cout << " sum=" << (0 + ... + values) << '\n';
}

int main() {
    sum(2, 4, 6);
    sum(); // 没有参数时，结果就是加法的初始值 0。
}
