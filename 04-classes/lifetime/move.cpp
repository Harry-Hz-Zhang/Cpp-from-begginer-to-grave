#include <iostream>
#include <memory>
#include <utility>

struct Page {
    std::unique_ptr<int> data;
};

int main() {
    Page a{std::make_unique<int>(7)};
    // Page 的默认移动操作会移动它的成员。这里移动的是独占指针。
    Page b = std::move(a);
    Page c{std::make_unique<int>(1)};
    c = std::move(b);  // c 先前持有的整数 1 也由独占指针负责释放。

    std::cout << (a.data == nullptr) << ' ' << (b.data == nullptr) << ' ' << *c.data << '\n';
}
