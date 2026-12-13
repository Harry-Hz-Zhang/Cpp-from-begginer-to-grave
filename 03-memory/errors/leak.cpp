// 这个示例故意写错，它回答：忘记写 delete 时，析构函数还会执行吗？
#include <iostream>

struct Page {
    int id;
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    Page* raw = new Page{1};
    std::cout << "use" << raw->id << ' ';
    // 这里故意没有写 delete raw。指针变量 raw 会随 main 结束而消失，
    // 但是堆上的 Page 没有人去析构，也没有人归还它占的空间。
    std::cout << "end\n";
}
