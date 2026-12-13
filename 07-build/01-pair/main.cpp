#include "square.h"
#include <iostream>

int main() {
    // 调用处只需要知道函数声明。链接器稍后会找到实现。
    std::cout << square(5) << '\n';
}
