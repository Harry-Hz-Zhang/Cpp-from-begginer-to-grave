// 这个示例回答：constexpr 函数和 consteval 函数差在哪里？
#include <iostream>

// constexpr 函数：实参在编译期已知时可以在编译期算完，也可以留到运行时再算。
constexpr int square(int x) { return x * x; }

// consteval 函数：只允许在编译期调用，实参必须是编译期就知道的值。
consteval int cube(int x) { return x * x * x; }

int main() {
    constexpr int fixed = square(3);   // 编译期算出 9，程序里直接存着 9。
    static_assert(fixed == 9);         // static_assert 在编译期检查，条件不成立就编译失败。
    int rows{4};
    int later = square(rows);          // rows 运行时才知道，这次调用在运行时执行。
    std::cout << fixed << ' ' << later << ' ' << cube(2) << '\n';
    // std::cout << cube(rows);        // 去掉开头的 //：rows 不是编译期常量，编译器会拒绝。
}
