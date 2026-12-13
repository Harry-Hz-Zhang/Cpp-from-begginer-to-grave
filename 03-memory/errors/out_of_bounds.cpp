// 这个示例故意写错，它回答：循环多走一步，读到数组外面的位置会发生什么？
#include <iostream>

int main() {
    int row[3]{3, 5, 7};
    int total{0};
    for (int i = 0; i <= 3; ++i) {   // 正确的条件是 i < 3，这里多走了一步。
        total += row[i];             // i 等于 3 时，row[3] 已经在数组外面。
    }
    std::cout << total << '\n';
}
