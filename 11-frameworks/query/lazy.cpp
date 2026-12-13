#include <array>
#include <iostream>

int main() {
    // 同一个下标代表同一行。第二列这里只放一维坐标。
    std::array ids{2, 4, 6, 8};
    std::array coordinates{10, 20, 30, 40};
    int reads = 0;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (ids[i] < 7) {
            // 先看第一列，确定有用才读第二列。
            std::cout << coordinates[i] << ' ';
            ++reads;
        }
    }
    std::cout << "reads=" << reads << '\n';
}
