#include <iostream>
#include <vector>

int main() {
    std::vector<int> ids;
    ids.reserve(10);
    std::cout << ids.size() << ' ';  // 此时还不能读 ids[0]。
    ids.push_back(7);
    std::cout << ids.size() << ' ';
    ids.resize(3);                   // 容器现在装了 7、0、0。
    std::cout << ids.size() << '\n';
}
