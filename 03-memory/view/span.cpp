#include <iostream>
#include <span>
#include <vector>

int main() {
    std::vector<float> row{2, 4, 6};  // vector 管理一段连续存放的数。
    std::span<const float> all{row};  // span 只记录从哪里开始、共有多少个元素。
    auto tail = all.subspan(1);       // 从下标 1 开始，一直取到末尾。

    row[2] = 9;  // 直接改原数组中的数，没有增删元素。
    std::cout << tail.size() << ' ' << tail[0] << ' ' << tail[1] << '\n';
}
