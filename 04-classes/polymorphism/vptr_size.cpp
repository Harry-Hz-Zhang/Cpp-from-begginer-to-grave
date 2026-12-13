// 这个示例回答：一个类只要有虚函数，它的每个对象里会多出什么？
#include <iostream>

struct Plain {
    int id;
    void show() const {}
};

struct Dynamic {
    int id;
    virtual void show() const {}   // 与上面只差一个 virtual。
};

int main() {
    // 三个数依次是：没有虚函数的对象大小、有虚函数的对象大小、一个指针的大小。
    std::cout << sizeof(Plain) << ' ' << sizeof(Dynamic) << ' ' << sizeof(void*) << '\n';
}
