// 故意出错的示例：让有符号整数加到溢出。只用来观察未定义行为检查器的报告。
#include <iostream>
#include <limits>

int main(int argc, char**) {
    int big = std::numeric_limits<int>::max();
    int next = big + argc;            // 不带参数运行时 argc 是 1，这次加法溢出了。
    std::cout << next << '\n';
}
