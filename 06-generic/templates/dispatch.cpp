#include <iostream>
#include <type_traits>
#include <vector>

template<class T>
auto count(const T& input) {
    if constexpr (std::is_integral_v<T>) {
        return input;        // 调用者已经给出了数量。
    } else {
        return input.size(); // 调用者给的是装着数据的容器。
    }
}

int main() {
    std::cout << count(5) << ' ' << count(std::vector<int>{8, 9}) << '\n';
}
