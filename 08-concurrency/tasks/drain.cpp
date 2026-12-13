#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>

int main() {
    std::queue<int> tasks;
    bool closed = false;
    std::mutex mutex;
    std::condition_variable changed;

    std::thread worker([&] {
        while (true) {
            std::unique_lock lock(mutex);
            // 有工作时可以取任务，确定不会再来任务时也得醒来。
            changed.wait(lock, [&] { return closed || !tasks.empty(); });
            if (tasks.empty()) {
                break;  // 通过上面的判断后队列仍为空，说明已经收工。
            }
            int task = tasks.front();
            tasks.pop();
            lock.unlock();
            std::cout << "task=" << task << '\n';
        }
    });

    {
        std::lock_guard lock(mutex);
        tasks.push(6);
        tasks.push(9);
        closed = true;  // 今后不再添加任务，已经排队的两项还要处理。
    }
    changed.notify_one();
    worker.join();
    std::cout << "stopped\n";
}
