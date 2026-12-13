// 这个示例回答：函数可能找不到结果时，返回类型应该怎样写？
#include <iostream>
#include <optional>

// 找到了返回下标，找不到返回 std::nullopt。调用方不用再记「-1 表示没找到」这种约定。
std::optional<int> find_row(int wanted) {
    int labels[]{2, 4, 6, 8};
    for (int row = 0; row < 4; ++row) {
        if (labels[row] == wanted) return row;
    }
    return std::nullopt;
}

int main() {
    // optional 可以直接当条件用：有值为真，没有值为假。下标 0 也是「有值」。
    if (const auto row = find_row(2)) {
        std::cout << "found " << *row << ' ';
    }
    if (const auto row = find_row(5)) {
        std::cout << "found " << *row << '\n';
    } else {
        std::cout << "missing\n";
    }
}
