// 这个示例回答：同一个符号在不同位置为什么意思不同？（只用本章已经学过的写法）
#include <iostream>

enum class Metric { L2, InnerProduct };

int main() {
    int flags = 1 << 2;                 // 左边是整数：<< 是左移，得到 4。
    std::cout << flags << ' ';          // 左边是输出流：<< 是输出。

    bool both = (flags & 4) != 0 && flags < 8;   // 一个 & 是按位与，两个 & 是逻辑与。
    std::cout << both << ' ';

    double ratio = static_cast<double>(flags) / 8;   // 这里的尖括号包住一个类型，不是小于和大于。
    std::cout << ratio * 2 << ' ';      // 两个数之间的 * 是乘法。

    Metric metric = Metric::InnerProduct;            // :: 左边是枚举类型，右边是它的一个选项。
    std::cout << (metric == Metric::L2) << '\n';     // std::cout 的 :: 左边是命名空间。
}
