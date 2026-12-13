// 这个示例回答：自己创建的线程怎样把计算结果交回给主线程？
#include <future>
#include <iostream>
#include <thread>

int main() {
    // promise 是「写结果的一端」，future 是「取结果的一端」，两者连着同一个存放结果的位置。
    std::promise<int> answer;
    std::future<int> result = answer.get_future();

    // promise 不能复制，只能用 std::move 把它交给工作线程。
    std::thread worker([promise = std::move(answer)]() mutable {
        promise.set_value(3 * 3 + 4 * 4);  // 写入结果，并唤醒正在 get 的线程。
    });

    // 结果还没写好时，get 会等。它只能调用一次。
    std::cout << "squared=" << result.get() << '\n';
    worker.join();
}
