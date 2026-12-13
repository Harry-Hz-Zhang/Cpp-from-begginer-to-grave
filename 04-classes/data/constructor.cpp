#include <iostream>

class Query {
public:
    // 构造函数与类同名，没有返回类型。冒号后面的列表用传入的值初始化成员。
    explicit Query(int limit) : limit_(limit) {}

    // 后面的 const 表示这个成员函数不会通过当前对象修改普通数据成员。
    int limit() const { return limit_; }

private:
    int limit_;  // 外部不能直接访问这个成员。
};

int main() {
    Query a{3};
    const Query b{5};
    std::cout << a.limit() << ' ' << b.limit() << '\n';
}
