// 这个示例回答：能不能先准备好一块内存，过一会儿再在这块内存上构造对象？
#include <iostream>
#include <new>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    // room 是栈上的一块字节数组，大小和对齐都按 Page 的要求准备。此时还没有 Page 对象。
    alignas(Page) unsigned char room[sizeof(Page)];
    std::cout << "room ";

    Page* page = new (room) Page{3};   // 圆括号里给出地址：不分配内存，只在这里执行构造函数。
    std::cout << "use" << page->id << ' ';

    page->~Page();   // 这块内存不是 new 分配的，所以不能 delete，只能手动执行析构函数。
    std::cout << "end\n";
}
