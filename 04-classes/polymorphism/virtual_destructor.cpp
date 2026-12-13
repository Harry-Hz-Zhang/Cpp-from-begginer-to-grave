#include <iostream>
#include <memory>

struct Operation {
    virtual ~Operation() { std::cout << "base\n"; }
};

struct Scan : public Operation {
    ~Scan() override { std::cout << "scan "; }
};

int main() {
    std::unique_ptr<Operation> op = std::make_unique<Scan>();
}   // op 离开作用域。先销毁派生类部分，再销毁基类部分。
