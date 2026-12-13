// 这个示例回答：assert 是做什么用的？它和返回错误有什么不同？
#include <cassert>
#include <iostream>

int at(const int* data, int size, int index) {
    // assert 检查「只要代码没写错就一定成立」的条件。条件不成立时程序立刻终止，并报告是哪一行。
    assert(index >= 0 && index < size);
    return data[index];
}

int main() {
    int rows[]{2, 4, 6};
    std::cout << at(rows, 3, 1) << '\n';
    // at(rows, 3, 5);   // 去掉开头的 //：下标越界，assert 会让程序停在这里。
}
