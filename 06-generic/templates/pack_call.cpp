// 这个示例回答：怎样把收到的一包参数原样交给另一个函数？
#include <iostream>
#include <string>

void show(int id, const std::string& name) {
    std::cout << id << ' ' << name << '\n';
}

template<class... Args>
void logged(const Args&... args) {
    std::cout << sizeof...(args) << " args: ";
    // args... 把参数包展开成用逗号隔开的一串实参。这次调用相当于 show(第一个, 第二个)。
    show(args...);
}

int main() {
    logged(7, std::string{"cat"});
}
