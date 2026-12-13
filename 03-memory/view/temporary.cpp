// 这个示例回答：函数返回的、没有名字的临时对象，到底活到哪一刻？
#include <iostream>

struct Trace {
    int id;
    explicit Trace(int n) : id(n) { std::cout << "make" << id << ' '; }
    ~Trace() { std::cout << "gone" << id << ' '; }
};

Trace make(int id) { return Trace{id}; }

int main() {
    {
        std::cout << make(1).id << ' ';   // 临时对象活到这条语句的分号，然后立刻销毁。
        std::cout << "next ";
        const Trace& kept = make(2);      // 只读引用直接绑定临时对象时，它的寿命延长到 kept 的作用域结束。
        std::cout << "kept" << kept.id << ' ';
    }
    std::cout << "end\n";
}
