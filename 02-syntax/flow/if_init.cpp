// 这个示例回答：if 的圆括号里出现分号，是什么意思？
#include <iostream>

int find_row(int wanted) {
    int labels[]{2, 4, 6, 8};
    for (int row = 0; row < 4; ++row) {
        if (labels[row] == wanted) return row;
    }
    return -1;
}

int main() {
    // 分号前面先声明并初始化 row，分号后面才是真正的条件。
    if (int row = find_row(6); row >= 0) {
        std::cout << "found " << row << ' ';
    } else {
        std::cout << "missing ";   // else 分支里也能用 row。
    }
    // 到这里上面的 row 已经不存在了，所以下面可以再用同一个名字。
    if (int row = find_row(5); row >= 0) {
        std::cout << "found " << row << '\n';
    } else {
        std::cout << "missing\n";
    }
}
