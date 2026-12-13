#include <iostream>

// T 是暂时留空的类型名，函数参数和返回值共用这个类型。
template<class T>
T square(T x) {
    return x * x;
}

int main() {
    std::cout << square<int>(3) << ' ' << square(1.5) << '\n';
}
