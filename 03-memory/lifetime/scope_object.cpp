// 这个示例回答：一个对象出生和消失的时候，能不能各自动执行一段代码？
#include <iostream>

struct Page {
    int id;

    // 构造函数与类型同名，对象创建时自动执行。冒号后面的 id(n) 用参数 n 初始化成员 id。
    explicit Page(int n) : id(n) { std::cout << "open" << id << ' '; }

    // 析构函数的名字是波浪号加类型名，对象销毁时自动执行。
    ~Page() { std::cout << "close" << id << ' '; }
};

int main() {
    {
        Page page{1};
        std::cout << "use" << page.id << ' ';
    }   // page 是栈上的局部对象，它在这个右花括号处销毁，析构函数在这里执行。
    std::cout << "end\n";
}
