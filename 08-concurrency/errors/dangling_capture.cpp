// 故意出错的示例：线程按引用捕获了一个局部变量，函数返回后这个变量已经销毁。
#include <chrono>
#include <iostream>
#include <thread>

std::thread start(int& total) {
    int count = 3;
    // 错在 [&]：count 也被按引用捕获了。线程睡醒时 start 早已返回，count 所在的内存已经归还。
    return std::thread([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        total += count;
    });
}

int main() {
    int total = 4;
    std::thread worker = start(total);
    worker.join();
    std::cout << "total=" << total << '\n';
}
