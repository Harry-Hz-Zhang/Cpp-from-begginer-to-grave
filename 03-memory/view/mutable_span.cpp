#include <iostream>
#include <span>

void double_values(std::span<int> values) {
    for (int& value : values) {  // 每轮都用引用访问原数组中的一个整数。
        value *= 2;
    }
}

int main() {
    int row[]{2, 4, 6};
    std::span<int> all{row};
    double_values(all.subspan(1));   // 把下标 1 及之后的元素交给函数。
    std::cout << row[0] << ' ' << row[1] << ' ' << row[2] << '\n';
}
