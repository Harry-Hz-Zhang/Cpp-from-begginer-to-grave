#include <future>
#include <iostream>

int main() {
    // 启动一项异步计算。两个坐标的差分别是 3 和 4。
    std::future<int> result = std::async(std::launch::async, [] {
        return 3 * 3 + 4 * 4;
    });

    // 如果工作还没做完，get 会等到拿到这次计算的结果。
    int squared_distance = result.get();
    std::cout << "squared=" << squared_distance << '\n';
}
