#include <iostream>

int main() {
    int rows{3};
    int batches{2};
    // 如果把三行数据平均分成两批，每批先放一行，还剩一行。
    std::cout << rows / batches << ' ' << rows % batches << ' ';

    // 先把一个数转换成 double，除法才会保留小数部分。
    double average = static_cast<double>(rows) / batches;
    std::cout << average << '\n';
}
