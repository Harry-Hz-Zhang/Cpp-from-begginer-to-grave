#include <iostream>

int main() {
    int requested = 5;
    int available = 3;
    // 局部的小计算结束时，return 只会退出匿名函数。
    int count = [&]() -> int {
        if (requested < available) return requested;
        return available;
    }();
    std::cout << "take=" << count << '\n';
}
