#include <iostream>

void visit() {
    int visits{0};            // 每次进入函数都会重新初始化这个局部变量。
    static int total{0};      // 这个局部变量在两次调用之间保留上次的值。
    ++visits;
    ++total;
    std::cout << visits << ':' << total << ' ';
}

int main() {
    visit();
    visit();
    std::cout << '\n';
}
