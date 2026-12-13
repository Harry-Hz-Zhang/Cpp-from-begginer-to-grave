#include <iostream>

int main() {
    int rows{3};            // int 存整数，花括号给它初值 3。
    float distance{1.5f};   // f 表示这个小数按 float 类型处理。
    bool visible{true};     // bool 只能表示真或假。
    char group{'A'};        // 单引号里的 A 是一个字符。

    rows = rows + 1;        // 先算右边，再把结果写回左边的变量。
    // 不加其他设置时，输出流用 1 表示真，用 0 表示假。
    std::cout << rows << ' ' << distance << ' ' << visible << ' ' << group << '\n';
}
