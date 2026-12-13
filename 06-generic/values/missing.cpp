#include <iostream>
#include <optional>

int main() {
    std::optional<int> found = 0;
    std::optional<int> missing = std::nullopt;
    // 只有打印时才借用 -1 表示没有命中。
    std::cout << found.value_or(-1) << ' ' << missing.value_or(-1) << '\n';
}
