// 这个示例回答：函数可以调用自己吗？它什么时候停下来？
#include <iostream>

// 计算 1 + 2 + ... + n。
int sum_to(int n) {
    if (n == 0) return 0;        // 终止条件：没有它，函数会一直调用自己，直到程序崩溃。
    return n + sum_to(n - 1);    // 把问题变小一点，再交给自己。
}

int main() {
    std::cout << sum_to(4) << '\n';  // 4 + 3 + 2 + 1 + 0
}
