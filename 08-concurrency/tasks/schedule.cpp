#include <array>
#include <atomic>
#include <cstddef>
#include <iostream>
#include <thread>

int main() {
    const std::array<int, 4> differences{1, 2, 3, 4};
    std::array<int, 4> squares{};
    std::atomic<std::size_t> next{0};

    auto work = [&] {
        while (true) {
            // 每次领到的是加一前的编号，因此两个线程不会领到同一项。
            auto i = next.fetch_add(1, std::memory_order_relaxed);
            if (i >= differences.size()) {
                break;
            }
            squares[i] = differences[i] * differences[i];
        }
    };
    std::thread a(work);
    std::thread b(work);
    a.join();
    b.join();

    // 按原来的编号输出，任务完成的先后顺序不影响答案。
    std::cout << "squares:";
    for (int value : squares) {
        std::cout << ' ' << value;
    }
    std::cout << '\n';
}
