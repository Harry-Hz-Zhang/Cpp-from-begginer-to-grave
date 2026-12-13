// 这个示例回答：有没有一种线程对象，离开作用域时会自己等线程结束？
#include <iostream>
#include <thread>

int main() {
    int sum = 0;
    {
        // std::jthread 的析构函数会先 join 再销毁，所以这里不用手写 worker.join()。
        std::jthread worker([&sum] { sum = 4 + 6; });
    }  // worker 在这个右花括号处析构。它等工作线程写完 sum 才放行。

    // 走到这里时工作线程一定已经结束，主线程可以安全地读 sum。
    std::cout << "sum=" << sum << '\n';
}
