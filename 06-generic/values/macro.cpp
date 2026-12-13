#include <iostream>

#define JOIN_INNER(a, b) a##b
#define JOIN(a, b) JOIN_INNER(a, b)

int main() {
    int JOIN(row_, id) = 9;  // 预处理之后，这一行声明的是 row_id。
    std::cout << row_id << '\n';
}
