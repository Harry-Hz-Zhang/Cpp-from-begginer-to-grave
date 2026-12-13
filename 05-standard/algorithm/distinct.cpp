#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::vector<int> columns{4, 2, 4, 2};
    std::sort(columns.begin(), columns.end()); // 相同列号先排到一起。
    auto stop = std::unique(columns.begin(), columns.end());
    // stop 指向保留部分之后的位置，容器长度还没变。
    std::cout << "size=" << columns.size() << " kept=" << stop - columns.begin() << '\n';
    columns.erase(stop, columns.end());
    std::cout << "size=" << columns.size() << '\n';
    for (int column : columns) std::cout << column << '\n';
}
