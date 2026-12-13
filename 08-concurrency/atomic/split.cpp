// 这个示例回答：变量已经是原子的，把「加一」拆成先读再写两句，结果还对吗？
#include <atomic>
#include <iostream>
#include <thread>

int main() {
    std::atomic<int> split{0};   // 用两句话加一。
    std::atomic<int> whole{0};   // 用一句 fetch_add 加一。

    auto work = [&] {
        for (int i = 0; i < 1'000'000; ++i) {
            const int old = split.load();  // 这一句是原子的。
            split.store(old + 1);          // 这一句也是原子的。但两句之间，别的线程可以插进来。
            whole.fetch_add(1);            // 读旧值和写新值合成了一次操作，插不进来。
        }
    };
    std::thread a(work);
    std::thread b(work);
    a.join();
    b.join();
    // split 通常远小于两百万，而且每次运行都不一样。whole 一定是两百万。
    std::cout << "split=" << split.load() << " whole=" << whole.load() << '\n';
}
