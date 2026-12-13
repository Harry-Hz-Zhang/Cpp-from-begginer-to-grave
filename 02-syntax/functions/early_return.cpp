#include <iostream>

int find_row(int wanted) {
    int labels[]{2, 4, 6, 8};
    for (int row = 0; row < 4; ++row) {
        if (labels[row] == wanted) {
            return row;   // 这句结束整个函数，同时把结果交给调用方。
        }
    }
    return -1;            // 本例约定 -1 表示没有匹配行。
}

int main() {
    std::cout << find_row(4) << ' ' << find_row(5) << '\n';
}
