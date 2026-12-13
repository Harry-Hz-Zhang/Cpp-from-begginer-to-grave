#include <algorithm>
#include <array>
#include <future>
#include <iostream>

// 每个分片只保留本组最小的距离平方。
int nearest(std::array<int, 3> distances) {
    return *std::min_element(distances.begin(), distances.end());
}

int main() {
    auto left = std::async(std::launch::async, nearest, std::array{9, 4, 7});
    auto right = std::async(std::launch::async, nearest, std::array{8, 2, 5});

    // 两份任务都已经启动。各取回一个局部最小值，再做最后一次比较。
    int a = left.get();
    int b = right.get();
    std::cout << "nearest=" << std::min(a, b) << '\n';
}
