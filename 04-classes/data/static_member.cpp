#include <iostream>

class Page {
public:
    Page() : id_(++created_) {}
    int id() const { return id_; }
    static int created() { return created_; }  // 静态成员函数不需要传入某个对象。

private:
    inline static int created_{0};  // 本例的两个对象共用这一个计数器。
    int id_;                        // 每个对象各存自己的编号。
};

int main() {
    Page first;
    Page second;
    std::cout << first.id() << ' ' << second.id() << ' ' << Page::created() << '\n';
}
