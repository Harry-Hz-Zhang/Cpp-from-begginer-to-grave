// 这个示例回答：几个共享指针持有同一个对象时，对象到底在哪一刻析构？
#include <iostream>
#include <memory>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    {
        auto table = std::make_shared<Page>(7);
        std::cout << table.use_count() << ' ';
        {
            auto reader = table;   // 只复制了共享指针，Page 仍然只有一个。
            std::cout << reader.use_count() << ' ';
        }   // reader 销毁，计数从 2 减到 1，Page 还不能析构。
        std::cout << table.use_count() << ' ';
    }   // 最后一个持有者 table 销毁，计数减到 0，Page 在这里析构。
    std::cout << "end\n";
}
