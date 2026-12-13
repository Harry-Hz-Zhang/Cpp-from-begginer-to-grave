// 这个示例回答：基类的构造函数需要参数时，派生类怎样把参数交给它？
#include <iostream>

class Operation {
public:
    explicit Operation(const char* name) : name_(name) { std::cout << "base:" << name_ << ' '; }
    ~Operation() { std::cout << "~base\n"; }

private:
    const char* name_;
};

class Scan : public Operation {
public:
    // 初始化列表的第一项写基类名，表示调用基类的构造函数。后面才是自己的成员。
    explicit Scan(int rows) : Operation("scan"), rows_(rows) { std::cout << "scan:" << rows_ << ' '; }
    ~Scan() { std::cout << "~scan "; }

private:
    int rows_;
};

int main() {
    Scan scan{3};
}   // 销毁的顺序与构造相反：先执行派生类的析构函数，再执行基类的析构函数。
