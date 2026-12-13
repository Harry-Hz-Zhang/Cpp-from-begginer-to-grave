#include <iostream>
#include <type_traits>

int main() {
    int row{7};
    const auto& cell = row;

    using Declared = decltype(cell);          // 编译器读出 cell 声明时的类型。
    using Value = std::decay_t<Declared>;     // 对这个整数引用，去掉引用和只读限定后得到 int。

    // is_same_v 比较两个类型。相同就打印 1，不同就打印 0。
    std::cout << std::is_same_v<Declared, const int&> << ' '
              << std::is_same_v<Value, int> << '\n';
}
