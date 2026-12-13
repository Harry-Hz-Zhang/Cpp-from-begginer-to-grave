#include <iostream>
#include <vector>

int main() {
    // 圆括号选中“个数、初始值”这一种构造方式。
    std::vector<int> copies(3, 7);
    // 这里的大括号让编译器把两个整数当作元素列表。
    std::vector<int> values{3, 7};
    std::cout << copies.size() << ' ' << copies.front() << '\n';
    std::cout << values.size() << ' ' << values.front() << '\n';
}
