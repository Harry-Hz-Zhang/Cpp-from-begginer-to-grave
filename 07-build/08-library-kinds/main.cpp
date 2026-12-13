// 四个程序共用这一个入口。它们的差别全在构建清单里。
#include "greet.h"
#include <iostream>

int main() {
    std::cout << greet() << '\n';
}
