#include <iostream>

int main() {
    int rows{};          // 第一次给整数一个值。空花括号把它初始化为 0。
    int saved = 3;       // 带类型的这句也在创建变量。
    std::cout << rows << ' ';

    rows = saved;        // rows 已经存在，这句把 3 写回同一个变量。
    rows += 2;           // 相当于 rows = rows + 2。
    std::cout << saved << ' ' << rows << '\n';
}
