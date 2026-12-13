#include <iostream>
#include <memory>
#include <utility>

int main() {
    auto original = std::make_unique<int>(7);  // 返回独占这个整数的智能指针。
    auto owner = std::move(original);          // owner 的移动构造接过所有权。
    std::cout << "empty=" << (original == nullptr) << " row=" << *owner << '\n';
}   // owner 离开作用域时负责释放整数。
