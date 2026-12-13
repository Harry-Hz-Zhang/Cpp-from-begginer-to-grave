// 这个示例回答：怎样把「用哪个函数来算」当成参数传进去？
#include <iostream>

int add(int a, int b) { return a + b; }
int multiply(int a, int b) { return a * b; }

// 第一个形参 op 是函数指针：它指向一个「接收两个 int、返回 int」的函数。
int apply(int (*op)(int, int), int a, int b) {
    return op(a, b);   // 通过指针调用，写法和直接调用函数一样。
}

int main() {
    std::cout << apply(add, 3, 4) << ' ' << apply(multiply, 3, 4) << '\n';
}
