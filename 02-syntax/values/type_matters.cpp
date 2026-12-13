// 这个示例回答：同样写 7 除以 2，为什么变量的类型不同，结果就不同？
#include <iostream>

int main() {
    int whole{7};        // 变量是内存里一块有名字的空间。int 规定这块空间按整数解释。
    double precise{7};   // double 规定这块空间按带小数的数解释，占的字节也更多。

    // 类型决定了除法怎样算：两个整数相除会丢掉小数部分。
    std::cout << whole / 2 << ' ' << precise / 2 << ' ';
    // 类型也决定了这块空间有多大。sizeof 给出它占几个字节。
    std::cout << sizeof(whole) << ' ' << sizeof(precise) << '\n';
}
