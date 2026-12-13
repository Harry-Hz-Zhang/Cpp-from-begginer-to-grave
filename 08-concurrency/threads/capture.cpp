// 这个示例回答：线程里的 lambda 应该按引用捕获，还是按值捕获？
#include <iostream>
#include <thread>

// 这个函数启动线程以后立刻返回，线程由调用者去 join。
std::thread start(int& total) {
    int count = 3;  // 局部变量。函数一返回它就销毁了，线程却可能还没开始运行。

    // count 按值捕获：线程带走的是自己的一份副本，不怕 start 先返回。
    // total 按引用捕获：它是 main 里的变量，main 会一直等到线程结束，所以引用始终有效。
    return std::thread([count, &total] { total += count; });
}

int main() {
    int total = 4;
    std::thread worker = start(total);
    worker.join();  // 先等线程结束，total 才能离开作用域。
    std::cout << "total=" << total << '\n';
}
