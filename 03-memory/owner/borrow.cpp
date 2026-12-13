#include <iostream>
#include <memory>

void print(const int* row) {
    std::cout << *row << ' ';   // 只借用这个整数。
}

int main() {
    auto owner = std::make_unique<int>(7);
    print(owner.get());         // get() 取出地址，owner 继续持有对象。
    std::cout << *owner << '\n';
}
