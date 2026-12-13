// 这个示例回答：把内存交给 vector 成员管理以后，拷贝、移动和析构还需要手写吗？
#include <iostream>
#include <utility>
#include <vector>

class Buffer {
public:
    Buffer() : data_{1, 2, 3} {}
    int* data() { return data_.data(); }

    // 这里没有写析构函数、拷贝构造、拷贝赋值、移动构造、移动赋值。
    // 编译器生成的版本会逐个成员去做，而 vector 自己已经把这五件事做对了。

private:
    std::vector<int> data_;   // vector 负责申请、深拷贝、移动和释放。第 5 章会专门讲它。
};

int main() {
    Buffer a;
    Buffer b = a;              // 编译器生成的拷贝构造调用 vector 的拷贝构造，得到深拷贝。
    b.data()[0] = 9;
    std::cout << a.data()[0] << ' ' << b.data()[0] << ' ' << (a.data() == b.data()) << ' ';
    const int* place = a.data();
    Buffer c = std::move(a);   // 编译器生成的移动构造调用 vector 的移动构造，只转交地址。
    std::cout << (c.data() == place) << '\n';
}
