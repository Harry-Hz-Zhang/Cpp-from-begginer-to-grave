#include <iostream>
#include <memory>

int main() {
    auto table = std::make_shared<int>(7);
    std::cout << table.use_count() << ' ';
    {
        auto reader = table;  // 两个智能指针持有同一个整数。
        std::cout << reader.use_count() << ' ';
    }                         // reader 在这里销毁，table 仍然持有这个整数。
    std::cout << table.use_count() << '\n';
}
