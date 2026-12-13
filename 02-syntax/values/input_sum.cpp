// 这个示例回答：怎样让程序从键盘读入两个整数，再打印它们的和？
#include <iostream>

int main() {
    int first{};
    int second{};
    std::cout << "two numbers: ";
    // >> 从标准输入读一个值，放进右边的变量。空格和换行都算分隔符。
    std::cin >> first >> second;
    std::cout << "sum=" << first + second << '\n';
}
