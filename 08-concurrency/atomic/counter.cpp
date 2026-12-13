#include <atomic>
#include <iostream>
#include <thread>

int main() {
    std::atomic<int> rows{0};
    auto append = [&](int count) {
        // 读旧值和加上 count 是同一次原子操作。这里只需要把数加对。
        rows.fetch_add(count, std::memory_order_relaxed);
    };

    std::thread a(append, 2);
    std::thread b(append, 3);
    a.join();
    b.join();
    std::cout << "rows=" << rows.load() << '\n';
}
