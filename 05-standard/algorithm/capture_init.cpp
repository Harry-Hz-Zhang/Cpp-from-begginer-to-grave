// 这个示例回答：lambda 的方括号里写等号（初始化捕获）是在做什么？
#include <iostream>
#include <memory>
#include <utility>

int main() {
    int base = 10;
    // 在方括号里新建一个只属于 lambda 的成员 limit，初值是 base + 1。
    auto above = [limit = base + 1](int n) { return n > limit; };
    std::cout << above(11) << above(12) << ' ';

    auto page = std::make_unique<int>(7);
    // 独占指针不能复制，只能移动。初始化捕获可以把它移进 lambda，让 lambda 成为新主人。
    auto reader = [owned = std::move(page)] { return *owned; };
    std::cout << reader() << ' ' << (page == nullptr) << '\n';
}
