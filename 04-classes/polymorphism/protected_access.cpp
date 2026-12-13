#include <iostream>

class Operation {
protected:
    int rows_{3};  // 派生类可以在自己的成员函数中访问这个成员。
};

class Scan : public Operation {
public:
    int after_reading(int added) const {
        return rows_ + added;
    }
};

int main() {
    Scan scan;
    std::cout << scan.after_reading(2) << '\n';  // 外部要通过公开函数读取结果。
}
