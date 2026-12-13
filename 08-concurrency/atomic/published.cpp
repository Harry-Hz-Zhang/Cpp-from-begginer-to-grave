// 这个示例回答：写线程一行一行地追加，读线程不等待也不加锁，怎样保证不会读到写了一半的行？
#include <array>
#include <atomic>
#include <cstddef>
#include <iostream>
#include <thread>

int main() {
    std::array<int, 3> rows{};          // 普通数组。位置事先留好，写线程只往后填。
    std::atomic<int> published{0};      // 已经发布了几行。读线程只看下标小于它的行。

    std::thread writer([&] {
        for (int i = 0; i < 3; ++i) {
            rows[static_cast<std::size_t>(i)] = (i + 1) * 10;      // 第一步：把这一行写完整。
            published.store(i + 1, std::memory_order_release);     // 第二步：发布「前 i+1 行可以读了」。
        }
    });

    int sum = 0;
    int seen = 0;  // 读线程已经处理到第几行。
    while (seen < 3) {
        // 读到几行就处理几行，没有新行就再看一次，不会停下来等。
        const int count = published.load(std::memory_order_acquire);
        for (; seen < count; ++seen) {
            sum += rows[static_cast<std::size_t>(seen)];  // 下标小于 count 的行一定已经写完。
        }
    }
    writer.join();
    std::cout << "published=" << published.load() << " sum=" << sum << '\n';
}
