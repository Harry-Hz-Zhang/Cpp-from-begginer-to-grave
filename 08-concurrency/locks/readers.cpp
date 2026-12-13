#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <thread>

int main() {
    std::shared_mutex mutex;
    int rows = 4;
    {
        // 写入时独占这把锁。完成这次更新之后，再启动两次查询。
        std::unique_lock write_lock(mutex);
        rows = 6;
    }

    auto read = [&](int& result) {
        // 两个读者可以同时持有共享锁，各自把读到的行数存到自己的变量。
        std::shared_lock read_lock(mutex);
        result = rows;
    };
    int first = 0, second = 0;
    std::thread a([&] { read(first); });
    std::thread b([&] { read(second); });
    a.join();
    b.join();
    std::cout << "total=" << first + second << '\n';
}
