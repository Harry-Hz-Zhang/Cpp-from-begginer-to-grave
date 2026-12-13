// 这个示例回答：只看函数的形参类型，怎样判断它是借用对象还是接管对象？
#include <iostream>
#include <memory>
#include <utility>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

// 形参是裸指针：函数只在调用期间看一眼，不负责释放。
void peek(const Page* page) { std::cout << "peek" << page->id << ' '; }

// 形参按值接收独占指针：调用方必须用 std::move 把所有权交进来。
void consume(std::unique_ptr<Page> page) {
    std::cout << "consume" << page->id << ' ';
}   // 形参 page 在这里销毁，它管理的 Page 随之析构。

int main() {
    auto owner = std::make_unique<Page>(7);
    peek(owner.get());
    std::cout << "still=" << (owner != nullptr) << ' ';
    consume(std::move(owner));
    std::cout << "still=" << (owner != nullptr) << '\n';
}
