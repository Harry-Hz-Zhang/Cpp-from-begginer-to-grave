#include <iostream>

int main() {
    int limit{0};
    int first{0};
    while (first < limit) {  // 执行前先判断条件。
        ++first;
    }

    int second{0};
    do {
        ++second;
    } while (second < limit);  // 执行后才判断，句尾有分号。
    std::cout << first << ' ' << second << '\n';
}
