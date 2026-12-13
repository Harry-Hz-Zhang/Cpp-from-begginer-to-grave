#include <iostream>

int main() {
    double score{3.75};
    // 目标类型写在尖括号内，待转换的表达式写在圆括号内。
    int positive = static_cast<int>(score);
    int negative = static_cast<int>(-score);
    // 两次转换都向零截断，原变量 score 仍然是 3.75。
    std::cout << positive << ' ' << negative << ' ' << score << '\n';
}
