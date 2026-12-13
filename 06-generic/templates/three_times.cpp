// 这个示例回答：不用模板时，给三种类型求平方要写几个函数？会出什么问题？
#include <iostream>

// 三个函数的函数体一字不差，只有类型不同。
int square_int(int x) { return x * x; }
float square_float(float x) { return x * x; }
double square_double(double x) { return x * x; }

int main() {
    std::cout << square_int(3) << ' ' << square_float(1.5f) << ' ' << square_double(2.5) << ' ';
    double half{2.5};
    // 用错了函数，编译器不会报错：2.5 被悄悄转换成 2，结果是 4 而不是 6.25。
    std::cout << square_int(half) << '\n';
}
