#include <iostream>

// 这是函数声明。它告诉编译器，square 接收一个 float，也返回一个 float。
float square(float value);

int main() {
    float dx{3};
    float dy{4};
    // 分两句调用，方便在断点处先观察 3，再观察 4。
    float x_squared = square(dx);  // 第一次调用返回 9。
    float y_squared = square(dy);  // 第二次调用返回 16。
    float distance_squared = x_squared + y_squared;
    std::cout << distance_squared << '\n';
}

// 这是函数定义。每次调用都有自己的局部变量 value。
float square(float value) {
    return value * value;
}
