// 这个示例回答：一个 & 的引用和两个 & 的引用，分别能接住哪些表达式？
#include <iostream>
#include <utility>

void show(int&) { std::cout << "left "; }     // 左值引用：接住有名字、之后还要用的对象。
void show(int&&) { std::cout << "right "; }   // 右值引用：接住临时的值，或调用方明确交出来的对象。

// value 的类型是右值引用，但是 value 这个名字本身有名字、可以反复使用，所以它是左值。
void pass(int&& value) { show(value); }

int main() {
    int row{7};
    show(row);              // row 是有名字的变量。
    show(7);                // 7 是字面量，用完就没有了。
    show(std::move(row));   // std::move 不搬任何东西，只是把 row 标记成“允许被接手”。
    pass(8);
    std::cout << '\n';
}
