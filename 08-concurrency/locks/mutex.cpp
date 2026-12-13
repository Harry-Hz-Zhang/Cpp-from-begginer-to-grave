#include <iostream>
#include <mutex>
#include <thread>

int main() {
    int rows = 0;
    std::mutex mutex;
    auto append = [&](int count) {
        // 两个线程都要读旧值、加上自己的数量、再写回。让它们轮流做完这组操作。
        std::lock_guard lock(mutex);
        rows += count;
    }; // 离开函数时，lock 的析构函数会解锁。

    std::thread a(append, 2);
    std::thread b(append, 3);
    a.join();
    b.join();
    std::cout << "rows=" << rows << '\n';
}
