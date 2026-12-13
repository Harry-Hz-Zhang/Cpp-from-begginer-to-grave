#include <iostream>

// 命名空间把相关名字放在一起。函数参数的个数不同，可以使用同一个名字。
namespace index_demo {
void add(int row) {
    std::cout << "one row: " << row << ' ';
}

void add(int first, int second) {
    std::cout << "two rows: " << first << ' ' << second << '\n';
}
}

int main() {
    index_demo::add(3);
    index_demo::add(3, 4);
}
