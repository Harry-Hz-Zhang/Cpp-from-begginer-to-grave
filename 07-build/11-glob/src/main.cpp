// 这个程序回答：清单用通配符收集源文件时，一共找到了几个？
#include <iostream>

int one(); // 定义在 src/one.cpp。

int main() {
    // SOURCE_COUNT 由清单数出来，再通过编译命令交给这里。
    std::cout << "源文件数=" << SOURCE_COUNT << " one()=" << one() << '\n';
}
