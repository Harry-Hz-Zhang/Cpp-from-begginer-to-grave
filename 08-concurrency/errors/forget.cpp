// 故意出错的示例：线程对象还管着一个线程就被销毁，观察程序怎样被终止。
#include <iostream>
#include <thread>

int main() {
    std::thread worker([] { std::cout << "working\n"; });
    // 这里既没有 join 也没有 detach。main 结束时 worker 要析构，标准库会直接终止整个程序。
}
