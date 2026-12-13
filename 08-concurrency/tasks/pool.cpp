// 这个示例回答：一个最小但完整的线程池由哪几部分组成，怎样让它把活干完再停？
#include <atomic>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

class Pool {
public:
    explicit Pool(int workers) {
        for (int i = 0; i < workers; ++i) {
            // [this] 让线程能访问这个对象的成员。对象必须活到线程结束，析构函数负责保证这一点。
            threads_.emplace_back([this] { run(); });
        }
    }

    // 提交一个任务：放进队列，再叫醒一个正在等的工作线程。
    void submit(std::function<void()> task) {
        {
            std::lock_guard lock(mutex_);
            tasks_.push(std::move(task));
        }
        changed_.notify_one();
    }

    // 优雅停机：不再接新任务，但已经排队的任务要做完，最后等每个工作线程退出。
    ~Pool() {
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
        }
        changed_.notify_all();  // 每个工作线程都要醒来看一眼，所以这里必须通知全部。
        for (std::thread& thread : threads_) {
            thread.join();
        }
    }

private:
    void run() {
        while (true) {
            std::function<void()> task;
            {
                std::unique_lock lock(mutex_);
                changed_.wait(lock, [this] { return closed_ || !tasks_.empty(); });
                if (tasks_.empty()) {
                    return;  // 已经关闭，而且队列空了，这个工作线程可以下班。
                }
                task = std::move(tasks_.front());
                tasks_.pop();
            }
            task();  // 在锁外执行任务，别的线程才能同时取下一个任务。
        }
    }

    std::mutex mutex_;
    std::condition_variable changed_;
    std::queue<std::function<void()>> tasks_;
    bool closed_ = false;
    std::vector<std::thread> threads_;  // 写在最后：线程启动时，上面的成员都已经构造好了。
};

int main() {
    std::atomic<int> sum{0};
    {
        Pool pool(2);
        for (int value : {1, 2, 3, 4}) {
            pool.submit([&sum, value] { sum.fetch_add(value * value); });
        }
    }  // pool 在这里析构：四个任务全部做完，两个工作线程都退出。
    std::cout << "sum=" << sum.load() << '\n';
}
