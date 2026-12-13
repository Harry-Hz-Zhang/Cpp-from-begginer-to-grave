// 这个示例回答：编译器什么时候会悄悄替我转换类型，花括号又拦住了哪一种？
#include <iostream>

int main() {
    double score{3.75};
    int rows = score;       // 隐式转换：小数悄悄变成 3，编译器默认不报错。
    double ratio = rows;    // 隐式转换：整数变成 3.0，这个方向不丢信息。
    // int strict{score};   // 花括号初始化拒绝会丢信息的转换。去掉开头的 // 就能看到报错。
    int strict{static_cast<int>(score)};  // 确实想丢掉小数时，用 static_cast 明说。
    std::cout << rows << ' ' << ratio / 2 << ' ' << strict << '\n';
}
