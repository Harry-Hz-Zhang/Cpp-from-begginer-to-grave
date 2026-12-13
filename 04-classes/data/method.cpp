#include <iostream>

class Index {
public:
    void add();  // 类里只写声明，定义放在类外。
    int size() const { return rows_; }

private:
    int rows_{0};
};

// Index:: 指明 add 属于哪个类。this 是指向当前对象的指针。
void Index::add() {
    ++this->rows_;  // 这里也可以直接写 ++rows_。
}

int main() {
    Index a;
    Index b;
    a.add();
    a.add();
    b.add();
    std::cout << a.size() << ' ' << b.size() << '\n';
}
