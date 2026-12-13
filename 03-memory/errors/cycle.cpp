// 这个示例故意写错，它回答：两个对象互相用共享指针持有对方时，谁来释放它们？
#include <iostream>
#include <memory>

struct Node {
    int id;
    std::shared_ptr<Node> next;   // 持有另一个节点，会让对方的计数加 1。
    explicit Node(int n) : id(n) {}
    ~Node() { std::cout << "free" << id << ' '; }
};

int main() {
    {
        auto a = std::make_shared<Node>(1);
        auto b = std::make_shared<Node>(2);
        a->next = b;
        b->next = a;   // 两个节点互相持有对方。
        std::cout << a.use_count() << ' ' << b.use_count() << ' ';
    }   // 局部变量 a 和 b 销毁，两个计数各减到 1，谁也降不到 0。
    std::cout << "end\n";
}
