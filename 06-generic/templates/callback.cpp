#include <cstddef>
#include <functional>
#include <iostream>

// 这里用三个布尔值代替位图，每个位置对应一行。
void for_each_visible(const std::function<void(std::size_t)>& visit) {
    bool visible[]{true, false, true};
    for (std::size_t row = 0; row < 3; ++row) {
        if (visible[row]) {
            visit(row);  // 遍历代码决定何时调用，调用方决定拿行号做什么。
        }
    }
}

int main() {
    for_each_visible([](std::size_t row) {
        std::cout << "row=" << row << '\n';
    });
}
