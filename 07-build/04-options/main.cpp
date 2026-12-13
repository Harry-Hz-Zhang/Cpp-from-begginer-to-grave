#include "settings.h"
#include <iostream>

int main() {
    // 头文件给出了 POINTS 和开关，编译命令提供了 FACTOR。
#if LESSON_VERBOSE
    std::cout << POINTS << " x " << FACTOR << " = ";
#endif
    std::cout << POINTS * FACTOR << '\n';
}
