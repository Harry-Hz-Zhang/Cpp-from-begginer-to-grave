#include <iostream>

int main() {
    int i{2};
    int before = i++;   // 保存旧值 2。执行完这句，i 是 3。
    std::cout << before << ' ' << i << ' ';

    int after = ++i;    // 先把 i 加到 4，再把新值交给 after。
    std::cout << after << ' ' << i << '\n';
}
