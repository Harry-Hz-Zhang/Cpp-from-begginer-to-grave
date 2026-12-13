#include <iostream>

int main() {
    bool visible[]{true, false, true, true};
    int next{0};
    int found{0};
    while (next < 4) {
        int row = next++;  // row 取得自增之前的行号，next 随后已经指向下一行。
        if (!visible[row]) {
            continue;      // 回到 while 的条件判断处。
        }
        std::cout << row << ' ';
        if (++found == 2) {
            break;         // 已经找到两行，直接离开循环。
        }
    }
    std::cout << '\n';
}
