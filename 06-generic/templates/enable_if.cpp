// 这个示例回答：C++20 之前的代码怎样限制模板参数？（只要求能读懂）
#include <concepts>
#include <iostream>
#include <type_traits>

// 旧写法：条件为假时 enable_if_t 不存在，这个模板就悄悄退出候选，不参与匹配。
template<class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
T next_old(T id) { return id + 1; }

// 新写法：用概念直接说出要求，意思完全相同。
template<std::integral T>
T next_new(T id) { return id + 1; }

int main() {
    // is_integral_v 是类型萃取：在编译期回答「这个类型是整数类型吗」。
    std::cout << std::is_integral_v<int> << std::is_integral_v<double> << ' ';
    std::cout << next_old(3) << ' ' << next_new(3) << '\n';
}
