#include <iostream>

class Query {
public:
    Query() = default;    // 让编译器生成无参构造函数。
    explicit Query(int n) : limit_(n) {}
    int limit() const { return limit_; }

private:
    int limit_{10};       // 构造函数没给这个成员单独指定初值时用 10。
};

int main() {
    Query a{};
    Query b{3};
    std::cout << a.limit() << ' ' << b.limit() << '\n';
}
