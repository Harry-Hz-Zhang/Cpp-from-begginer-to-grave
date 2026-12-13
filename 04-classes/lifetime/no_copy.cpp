#include <iostream>
#include <type_traits>

class Engine {
public:
    Engine() = default;
    Engine(const Engine&) = delete;             // 禁止用另一个对象来拷贝构造。
    Engine& operator=(const Engine&) = delete;  // 也禁止拷贝赋值。
};

int main() {
    // 这三个问题在编译时就有答案。1 表示允许，0 表示不允许。
    std::cout << std::is_default_constructible_v<Engine> << ' '
              << std::is_copy_constructible_v<Engine> << ' '
              << std::is_copy_assignable_v<Engine> << '\n';
}
