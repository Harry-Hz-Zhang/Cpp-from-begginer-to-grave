#include <iostream>

float squared(float x) { return x * x; }
float doubled(float x) { return x + x; }

// 这种指针指向一个接收 float、返回 float 的函数。
using Compute = float (*)(float);

int main() {
    Compute compute = &squared;
    std::cout << compute(3) << ' ';
    compute = &doubled;  // 调用写法没变，但这次换了一个函数。
    std::cout << compute(3) << '\n';
}
