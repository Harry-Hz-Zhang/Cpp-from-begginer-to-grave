#include <iostream>
#include <thread>

int main() {
    int sum = 0;
    // 新线程通过引用访问 main 里的 sum。
    std::thread worker([&sum] {
        sum = 4 + 6;
    });

    // 只有工作线程写完并退出后，主线程才会读这个结果。
    worker.join();
    std::cout << "sum=" << sum << '\n';
}
