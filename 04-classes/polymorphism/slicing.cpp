// 这个示例回答：把派生类对象按值传给接收基类的函数，派生类的那部分去了哪里？
#include <iostream>

struct Operation {
    virtual ~Operation() = default;
    virtual const char* name() const { return "base"; }
};

struct Scan : Operation {
    const char* name() const override { return "scan"; }
};

// 按值接收：形参是一个全新的 Operation 对象，复制时只留下了基类部分。这叫对象切片。
void by_value(Operation op) { std::cout << op.name() << ' '; }

// 按引用接收：形参只是原对象的另一个名字，原对象仍然是完整的 Scan。
void by_reference(const Operation& op) { std::cout << op.name() << '\n'; }

int main() {
    Scan scan;
    by_value(scan);
    by_reference(scan);
}
