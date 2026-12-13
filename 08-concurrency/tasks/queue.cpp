#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>

int main() {
    std::queue<int> tasks;
    std::mutex mutex;
    std::condition_variable available;

    std::thread consumer([&] {
        std::unique_lock lock(mutex);
        // 暂时没有任务时，等待操作会释放锁，让生产者有机会入队。
        available.wait(lock, [&] { return !tasks.empty(); });
        int task = tasks.front();
        tasks.pop();
        lock.unlock();
        std::cout << "task=" << task << '\n';
    });

    {
        std::lock_guard lock(mutex);
        tasks.push(6);
    }
    // 先把任务放好，再提醒一个等待者重新检查队列。
    available.notify_one();
    consumer.join();
}
