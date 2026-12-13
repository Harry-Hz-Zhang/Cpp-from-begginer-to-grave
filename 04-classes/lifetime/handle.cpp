#include <iostream>
#include <memory>
#include <utility>

// 句柄是一种让调用方使用资源的小对象。这里用共享指针代替数据库自己的计数逻辑。
struct Handle {
    std::shared_ptr<int> page;

    long users() const { return page.use_count(); }
};

int main() {
    Handle table{std::make_shared<int>(7)};
    std::cout << table.users() << ' ';
    {
        Handle copy = table;
        std::cout << copy.users() << ' ';
        Handle reader = std::move(copy);
        std::cout << reader.users() << ' ';
    }
    std::cout << table.users() << '\n';
}
