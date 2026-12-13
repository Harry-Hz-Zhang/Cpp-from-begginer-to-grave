// 第二个包含 twice.h 的源文件。这里又贴进来一份 twice 的函数体。
#include "twice.h"
#include <iostream>

int helper(); // helper 的定义在 helper.cpp，这里只写声明。

int main() {
    std::cout << twice(2) + helper() << '\n';
}
