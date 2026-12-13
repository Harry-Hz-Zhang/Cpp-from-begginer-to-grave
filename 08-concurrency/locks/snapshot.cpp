#include <iostream>
#include <memory>
#include <mutex>
#include <shared_mutex>

int main() {
    std::shared_mutex mutex;
    auto current = std::make_shared<const int>(4);
    std::shared_ptr<const int> reading;

    // 用两个作用域按顺序模拟一次读和一次替换，便于观察对象寿命。
    {
        std::shared_lock lock(mutex);
        reading = current;
    }
    {
        std::unique_lock lock(mutex);
        current = std::make_shared<const int>(6);
    }
    // 读者持有的指针仍然指向旧对象。新查询拿到的会是新对象。
    std::cout << "old=" << *reading << " new=" << *current << '\n';
}
