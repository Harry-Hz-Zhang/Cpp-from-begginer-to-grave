// 这个示例回答：带参数的宏为什么要给参数和整个宏体都加上括号？
#include <iostream>

// 宏只做文字替换，不懂运算优先级。
#define SQUARE_BAD(x) x * x
// 每个参数加一层括号，整个结果再加一层括号。
#define SQUARE(x) ((x) * (x))

int main() {
    // SQUARE_BAD(1 + 2) 被替换成 1 + 2 * 1 + 2，先算乘法，结果是 5。
    std::cout << SQUARE_BAD(1 + 2) << ' ';
    // SQUARE(1 + 2) 被替换成 ((1 + 2) * (1 + 2))，结果是 9。
    std::cout << SQUARE(1 + 2) << '\n';
}
