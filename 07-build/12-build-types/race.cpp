// 故意出错的示例：两个线程不加保护地改同一个变量。只用来观察线程检查器的报告。
// std::thread 这里先照着运行，第 8 章会专门讲线程和数据竞争。
#include <iostream>
#include <thread>

int counter = 0;

void add_many() {
    for (int i = 0; i < 1000; ++i) {
        ++counter;                    // 两个线程同时读改写，结果不可靠。
    }
}

int main() {
    std::thread first(add_many);
    std::thread second(add_many);
    first.join();
    second.join();
    std::cout << counter << '\n';
}
