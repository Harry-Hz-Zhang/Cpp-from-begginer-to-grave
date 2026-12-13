#include <iostream>
#include <thread>

int visit() {
    // 每个线程第一次经过这里时，都会得到自己的一份计数。
    thread_local int visits = 0;
    return ++visits;
}

int main() {
    int first = 0;
    int second = 0;
    std::thread a([&first] {
        visit();
        first = visit();
    });
    std::thread b([&second] { second = visit(); });
    a.join();
    b.join();
    std::cout << "visits=" << first << ' ' << second << '\n';
}
