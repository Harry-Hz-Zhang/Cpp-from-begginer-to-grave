#include <iostream>

struct Within {
    int limit;

    // 写成对象名加括号时，编译器就会调用这个成员函数。
    bool operator()(int distance) const {
        return distance <= limit;
    }
};

int main() {
    Within near{3};  // 对象记住了允许的最大距离。
    std::cout << near(2) << ' ' << near(5) << '\n';
}
