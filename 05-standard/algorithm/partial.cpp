// 这个示例回答：只要最小的两个数，有必要把整个数组排好序吗？
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::vector<int> distances{9, 4, 7, 1, 8};
    // 只保证前两个位置放着最小的两个数并且已经排好，后面三个位置的顺序不作保证。
    std::partial_sort(distances.begin(), distances.begin() + 2, distances.end());
    std::cout << distances[0] << ' ' << distances[1] << '\n';
    distances.resize(2);   // 丢掉后面用不到的部分。
    std::cout << distances.size() << '\n';
}
