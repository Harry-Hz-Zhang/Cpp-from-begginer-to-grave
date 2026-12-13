// 这个示例回答：函数按值接收共享指针，和按只读引用接收，计数有什么不同？
#include <iostream>
#include <memory>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

// 工厂函数按值返回共享指针，调用方成为第一个持有者。
std::shared_ptr<Page> open_page(int id) { return std::make_shared<Page>(id); }

// 按值接收：形参是一个新的共享指针，调用期间多一个持有者。
void by_value(std::shared_ptr<Page> page) { std::cout << page.use_count() << ' '; }

// 按只读引用接收：形参只是调用方那个共享指针的另一个名字，计数不变。
void by_reference(const std::shared_ptr<Page>& page) { std::cout << page.use_count() << ' '; }

int main() {
    {
        auto table = open_page(7);
        by_value(table);
        by_reference(table);
    }
    std::cout << "end\n";
}
