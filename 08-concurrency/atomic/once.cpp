// 这个示例回答：两个线程同时想「启动服务」，怎样保证只有一个成功？
#include <atomic>
#include <iostream>
#include <thread>

int main() {
    std::atomic<bool> running{false};
    std::atomic<int> winners{0};

    auto start = [&] {
        bool expected = false;  // 我以为它现在是 false。
        // 只有当 running 真的还是 false 时才把它改成 true，「比较」和「改写」是一次完成的。
        // 比较失败时返回 false，并且把 running 当前的值写回 expected。
        if (running.compare_exchange_strong(expected, true)) {
            winners.fetch_add(1);  // 抢到启动权的线程才会走到这里。
        }
    };
    std::thread a(start);
    std::thread b(start);
    a.join();
    b.join();
    std::cout << "winners=" << winners.load() << " running=" << running.load() << '\n';
}
