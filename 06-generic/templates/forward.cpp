#include <iostream>
#include <utility>

void accept(int&)  { std::cout << "left\n"; }
void accept(int&&) { std::cout << "right\n"; }

template<class T>
void relay(T&& value) {
    accept(value);                  // 直接使用有名字的形参，表达式是左值。
    accept(std::forward<T>(value)); // 保留调用者传入时的左值或右值类别。
}

int main() {
    int id = 7;
    relay(id);
    relay(9);
}
