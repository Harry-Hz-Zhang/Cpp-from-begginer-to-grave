// 故意出错的示例：两个线程按相反的顺序拿两把锁，观察它们怎样互相卡住。
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>

struct Table {
    std::mutex mutex;
    int rows = 10;
};

// 先锁来源，再锁目标。单独看没有问题，两个方向同时搬就会出事。
void move_row(Table& from, Table& to) {
    std::lock_guard first(from.mutex);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));  // 故意停一下，让对方有时间拿到另一把锁。
    std::lock_guard second(to.mutex);
    --from.rows;
    ++to.rows;
}

int main() {
    Table a, b;
    std::thread one([&] { move_row(a, b); });
    std::thread two([&] { move_row(b, a); });
    one.join();
    two.join();
    std::cout << "a=" << a.rows << " b=" << b.rows << '\n';  // 这一行永远不会执行。
}
