// 这个示例回答：名字最前面只有两个冒号、左边什么都没有，是什么意思？
#include <iostream>

const char* name() { return "global"; }   // 这个函数不在任何命名空间里，属于全局范围。

namespace engine {
const char* name() { return "engine"; }

void report() {
    // 不写前缀时，编译器先在当前命名空间里找，找到的是 engine::name。
    std::cout << name() << ' ';
    // 开头的 :: 表示「从最外层的全局范围找」，于是跳过了 engine 里的同名函数。
    std::cout << ::name() << '\n';
}
}

int main() {
    engine::report();
}
