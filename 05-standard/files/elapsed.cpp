// 这个示例回答：怎样量出一段代码运行了多久？
#include <chrono>
#include <iostream>
#include <thread>

int main() {
    using Clock = std::chrono::steady_clock;   // 只会往前走的时钟，适合量时间差。
    const auto start = Clock::now();           // 记下开始的时刻。
    std::this_thread::sleep_for(std::chrono::milliseconds(20));   // 用睡眠代替一段耗时的工作。
    const auto elapsed = Clock::now() - start; // 两个时刻相减得到一段时长。
    // duration_cast 把时长换算成指定的单位，count() 取出其中的数字。
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
    std::cout << "at least 20ms: " << (ms >= 20) << '\n';
}
