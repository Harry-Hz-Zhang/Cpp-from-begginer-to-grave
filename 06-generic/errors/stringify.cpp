// 这个示例回答：宏里的单个井号 # 起什么作用？
#include <iostream>

// #expr 把传进来的参数原样变成一段带双引号的文字。同一个参数既能当文字打印，又能当代码执行。
#define SHOW(expr) std::cout << #expr << " = " << (expr) << '\n'

int main() {
    int rows{3};
    SHOW(rows * 2);   // 展开成 std::cout << "rows * 2" << " = " << (rows * 2) << '\n'
    SHOW(rows > 5);
}
