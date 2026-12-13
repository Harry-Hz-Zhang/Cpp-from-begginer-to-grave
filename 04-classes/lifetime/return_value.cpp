// 这个示例回答：函数按值返回一个局部对象，这个对象到底被拷贝了几次？
#include <iostream>

struct Trace {
    Trace() { std::cout << "make "; }
    Trace(const Trace&) { std::cout << "copy "; }
    Trace(Trace&&) noexcept { std::cout << "move "; }
};

Trace build() {
    Trace local;
    return local;   // 直接写名字。编译器会把 local 直接造在调用方准备好的位置上。
}

int main() {
    Trace result = build();
    std::cout << "end\n";
}
