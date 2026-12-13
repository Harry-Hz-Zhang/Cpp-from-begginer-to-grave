// 这个示例回答：条件变量的 wait 为什么一定要带上判断条件？
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>

int main() {
    std::queue<int> tasks;
    std::mutex mutex;
    std::condition_variable available;

    // 生产者先把任务放好并发出通知。这时还没有任何人在等，这次通知就「落空」了。
    {
        std::lock_guard lock(mutex);
        tasks.push(6);
    }
    available.notify_one();

    std::unique_lock lock(mutex);
    // 写法一：不带条件，只等通知。通知已经过去了，所以它等不到，半秒后超时。
    // 这里用 wait_for 限定最多等半秒。换成不限时的 wait，程序就永远停在这里。
    const auto status = available.wait_for(lock, std::chrono::milliseconds(500));
    std::cout << "no predicate: " << (status == std::cv_status::timeout ? "timeout" : "notified") << '\n';

    // 写法二：带条件。wait 先检查条件，队列里已经有任务，所以根本不用睡，立刻返回。
    available.wait(lock, [&] { return !tasks.empty(); });
    std::cout << "with predicate: task=" << tasks.front() << '\n';
}
