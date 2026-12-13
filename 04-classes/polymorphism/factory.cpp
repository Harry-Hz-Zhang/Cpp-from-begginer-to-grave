#include <iostream>
#include <memory>

struct Operation {
    virtual void execute() const = 0;
    virtual ~Operation() = default;  // 通过基类指针销毁对象时，也会调用具体类的析构函数。
};

struct Scan final : public Operation {
    void execute() const override { std::cout << "scan\n"; }
};

// 工厂函数负责创建具体对象。调用者接收一个独占指针，负责管理对象的寿命。
std::unique_ptr<Operation> make_operation() {
    return std::make_unique<Scan>();
}

int main() {
    auto op = make_operation();
    op->execute();
}
