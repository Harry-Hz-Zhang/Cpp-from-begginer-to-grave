// 这个程序回答：一个没有 .cpp 的库，怎样被别人使用？
#include "polite/polite.h"
#include <iostream>

int main() {
    std::cout << polite("reader") << '\n';
}
