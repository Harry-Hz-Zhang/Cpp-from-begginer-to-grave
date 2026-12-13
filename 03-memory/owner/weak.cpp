#include <iostream>
#include <memory>

int main() {
    std::weak_ptr<int> observer;
    {
        auto table = std::make_shared<int>(7);
        observer = table;
        auto reader = observer.lock();  // 此时对象还在，lock 返回一个共享所有者。
        std::cout << *reader << ' ';
    }   // reader 和 table 依次销毁，observer 不会留住那个整数。
    std::cout << "expired=" << observer.expired() << '\n';
}
