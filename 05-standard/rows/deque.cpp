// 这个示例回答：想在一列数据的两头都能快速添加和删除，用什么容器？
#include <deque>
#include <iostream>

int main() {
    std::deque<int> window{5};
    window.push_back(7);     // 在末尾添加。
    window.push_front(3);    // 在开头添加。vector 没有这个成员函数。
    window.pop_back();       // 从末尾移走 7。
    std::cout << window.front() << ' ' << window.back() << ' ' << window.size() << '\n';
}
