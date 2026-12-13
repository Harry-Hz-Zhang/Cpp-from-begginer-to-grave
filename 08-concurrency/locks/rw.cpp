// 这个示例回答：读线程和写线程真的同时运行时，读写锁保护了什么？
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <thread>

int main() {
    std::shared_mutex mutex;
    int rows = 0;       // 表里有几行。
    int checksum = 0;   // 约定它永远等于 rows 的两倍。写入者要分两句才能改完。
    int broken = 0;     // 读者发现约定被破坏的次数。

    std::thread writer([&] {
        for (int i = 0; i < 20'000; ++i) {
            std::unique_lock lock(mutex);  // 独占：改这两个数的中途，不允许任何读者进来。
            ++rows;
            checksum += 2;
        }
    });
    auto read = [&](int& bad) {
        for (int i = 0; i < 20'000; ++i) {
            std::shared_lock lock(mutex);  // 共享：两个读者可以同时持有，但会把写入者挡在外面。
            if (checksum != rows * 2) {
                ++bad;
            }
        }
    };
    int bad_a = 0, bad_b = 0;
    std::thread a([&] { read(bad_a); });
    std::thread b([&] { read(bad_b); });
    writer.join();
    a.join();
    b.join();
    broken = bad_a + bad_b;
    std::cout << "rows=" << rows << " broken=" << broken << '\n';
}
