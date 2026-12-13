// 这个示例回答：把一个类拆成头文件和源文件以后，使用它的代码要写什么？
#include <iostream>

#include "counter.h"   // 只包含头文件。add 的函数体在 counter.cpp 里，由链接器接上。

int main() {
    Counter rows;
    rows.add();
    rows.add();
    std::cout << rows.size() << '\n';
}
