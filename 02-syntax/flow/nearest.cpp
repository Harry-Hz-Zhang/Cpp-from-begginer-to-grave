#include <iostream>

int main() {
    float distances[]{5, 2, 4};  // 编译器根据初值个数确定数组长度。
    float best = distances[0];
    // 每轮把一个元素的值交给 d。依次读到 5、2、4 时，best 依次变成 5、2、2。
    for (float d : distances) {
        if (d < best) {
            best = d;
        }
    }
    std::cout << "best=" << best << '\n';
}
