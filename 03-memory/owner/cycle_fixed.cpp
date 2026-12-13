// 这个示例回答：两个对象需要互相找到对方时，怎样写才不会谁也释放不掉？
#include <iostream>
#include <memory>

struct Node {
    int id;
    std::weak_ptr<Node> next;   // 弱指针只记住对方在哪里，不让对方的计数加 1。
    explicit Node(int n) : id(n) {}
    ~Node() { std::cout << "free" << id << ' '; }
};

int main() {
    {
        auto a = std::make_shared<Node>(1);
        auto b = std::make_shared<Node>(2);
        a->next = b;
        b->next = a;
        std::cout << a.use_count() << ' ' << b.use_count() << ' ';
    }   // 后创建的 b 先销毁，计数从 1 减到 0，节点 2 析构。随后节点 1 析构。
    std::cout << "end\n";
}
