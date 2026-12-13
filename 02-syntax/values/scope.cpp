#include <iostream>

int main() {
    int limit{2};
    std::cout << limit << ' ';
    {
        int limit{5};   // 这里创建了另一个变量，暂时遮住外层的同名变量。
        std::cout << limit << ' ';
    }                   // 内层的 limit 到这里就结束了。
    std::cout << limit << '\n';
}
