// 这个示例回答：一个操作要同时用两把锁时，怎样写才不会和别的线程互相卡住？
#include <iostream>
#include <mutex>
#include <thread>

struct Table {
    std::mutex mutex;
    int rows = 10;
};

void move_row(Table& from, Table& to) {
    // std::scoped_lock 一次接收两把锁。它内部保证不会出现「各拿一把、互相等待」的局面。
    std::scoped_lock lock(from.mutex, to.mutex);
    --from.rows;
    ++to.rows;
}  // 离开函数时两把锁一起放开。

int main() {
    Table a, b;
    // 两个线程搬的方向相反，各搬十万次。总行数应当始终是 20。
    std::thread one([&] {
        for (int i = 0; i < 100'000; ++i) {
            move_row(a, b);
        }
    });
    std::thread two([&] {
        for (int i = 0; i < 100'000; ++i) {
            move_row(b, a);
        }
    });
    one.join();
    two.join();
    std::cout << "a=" << a.rows << " b=" << b.rows << '\n';
}
