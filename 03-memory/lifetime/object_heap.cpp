// 这个示例回答：对一个带构造函数和析构函数的对象写 new 和 delete，各自做了哪两件事？
#include <iostream>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    Page* raw = new Page{1};   // new 先在堆上分配一块空间，再在这块空间上执行构造函数。
    std::cout << "use" << raw->id << ' ';   // 指针后面用箭头访问成员。
    delete raw;                // delete 先执行析构函数，再把这块空间还给堆。
    std::cout << "end\n";
}
