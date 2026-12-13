#include <iostream>

int main() {
    float coordinates[3]{2, 4, 6};  // 这个数组连续存放三个 float。
    // i 只在循环开始时初始化一次。每次进入循环体之前，程序都会检查 i < 3。
    for (int i = 0; i < 3; ++i) {
        std::cout << i << '=' << coordinates[i] << ' ';
        // 本轮结束时 ++i 把 i 加一。当 i 到达 3 时，循环已经结束。
    }
    std::cout << '\n';
}
