#include <iostream>
#include <utility>

// 这个类只报告调用顺序，本身不持有资源。
struct Trace {
    Trace() = default;
    Trace(const Trace&) { std::cout << "copy "; }
    Trace& operator=(const Trace&) {
        std::cout << "assign ";
        return *this;
    }
    // 两个移动操作都带 noexcept，表示承诺不抛出异常。讲义的 noexcept 一节解释原因。
    Trace(Trace&&) noexcept { std::cout << "move "; }
    Trace& operator=(Trace&&) noexcept {
        std::cout << "replace\n";
        return *this;
    }
};

int main() {
    Trace a;
    Trace b = a;              // b 在这一句创建。
    b = a;                    // b 已经存在。
    Trace c = std::move(a);   // c 在这一句创建。
    c = std::move(b);         // c 已经存在。
}
