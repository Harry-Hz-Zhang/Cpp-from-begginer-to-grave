// 这个示例回答：创建类模板的对象时，尖括号什么时候可以不写？
#include <array>
#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>

int main() {
    std::pair entry{7, 1.5};               // 编译器根据初值推断出 std::pair<int, double>。
    std::vector ids{2, 4, 6};              // 推断出 std::vector<int>。
    std::array coordinates{1.5f, 2.5f};    // 推断出 std::array<float, 2>，连长度也推断出来了。

    std::cout << entry.second << ' ' << ids.size() << ' ' << coordinates.size() << ' ';
    // is_same_v 比较两个类型是否相同，用来确认推断的结果。
    std::cout << std::is_same_v<decltype(ids), std::vector<int>> << '\n';
}
