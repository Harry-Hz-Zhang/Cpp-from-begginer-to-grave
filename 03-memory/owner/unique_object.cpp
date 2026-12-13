// 这个示例回答：把堆上的对象交给独占指针以后，谁在什么时候替我们执行 delete？
#include <iostream>
#include <memory>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    {
        // make_unique 同样是先分配、再构造，然后把地址交给 owner 保管。
        std::unique_ptr<Page> owner = std::make_unique<Page>(2);
        std::cout << "use" << owner->id << ' ';
    }   // owner 自己是栈上的局部对象。它在这里销毁，它的析构函数替我们执行 delete。
    std::cout << "end\n";
}
