#include <chrono>
#include <iostream>

int main() {
    // steady_clock 适合测量两次读数之间经过的时间。
    auto start = std::chrono::steady_clock::now();
    int total = 0;
    for (int value : {1, 2, 3}) total += value * value;
    auto elapsed = std::chrono::steady_clock::now() - start;
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed);
    std::cout << "total=" << total << " ns=" << ns.count() << '\n';
}
