#include <atomic>
#include <iostream>
#include <thread>

int main() {
    int row = 0;
    std::atomic<bool> ready{false};

    std::thread writer([&] {
        row = 6;
        // 先填好数据，再公布本次写入已经完成。
        ready.store(true, std::memory_order_release);
        ready.notify_one();
    });

    // 只要标记仍为 false，就继续等。读到上面的 true 后，主线程才能读 row。
    ready.wait(false, std::memory_order_acquire);
    std::cout << "row=" << row << '\n';
    writer.join();
}
