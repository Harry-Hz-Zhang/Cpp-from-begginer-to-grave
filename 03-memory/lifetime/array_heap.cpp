#include <iostream>

int main() {
    int* rows = new int[3]{3, 5, 7};  // 这里动态创建了一个数组。rows 指向第一个整数。
    std::cout << rows[0] << ' ' << rows[1] << ' ' << rows[2] << '\n';
    delete[] rows;                   // 一次释放整个数组。方括号与 new[] 配对。
}
