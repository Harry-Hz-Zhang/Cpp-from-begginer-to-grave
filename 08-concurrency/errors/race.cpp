// 故意出错的示例：两个线程不加保护地对同一个整数各加一百万次，观察结果为什么不到两百万。
#include <iostream>
#include <thread>

int main() {
    int rows = 0;  // 普通整数，没有任何保护。
    auto append = [&rows] {
        for (int i = 0; i < 1'000'000; ++i) {
            ++rows;  // 读旧值、加一、写回是三步，另一个线程可能插进来。
        }
    };
    std::thread a(append);
    std::thread b(append);
    a.join();
    b.join();
    std::cout << "rows=" << rows << " expected=2000000\n";
}
