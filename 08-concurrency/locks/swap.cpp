// 这个示例回答：读线程正在用旧版本时，写线程把它换成了新版本，旧版本什么时候销毁？
#include <iostream>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>

struct Index {
    int version;
    int doubled;  // 建好以后永远等于 version 的两倍，而且不再修改。
};

int main() {
    std::shared_mutex mutex;  // 这把锁只保护 current 这个指针本身。
    auto current = std::make_shared<const Index>(Index{0, 0});
    int broken = 0;

    std::thread writer([&] {
        for (int v = 1; v <= 1000; ++v) {
            auto next = std::make_shared<const Index>(Index{v, v * 2});  // 新版本在锁外慢慢建好。
            std::unique_lock lock(mutex);
            current = std::move(next);  // 锁里只做一次指针替换。
        }
    });
    std::thread reader([&] {
        for (int i = 0; i < 1000; ++i) {
            std::shared_ptr<const Index> mine;
            {
                std::shared_lock lock(mutex);
                mine = current;  // 锁里只复制指针。复制之后这个版本至少还有我这一个持有者。
            }
            if (mine->doubled != mine->version * 2) {  // 锁外使用。即使 current 已被换掉，mine 指向的对象仍然活着。
                ++broken;
            }
        }
    });
    writer.join();
    reader.join();
    std::cout << "version=" << current->version << " broken=" << broken << '\n';
}
