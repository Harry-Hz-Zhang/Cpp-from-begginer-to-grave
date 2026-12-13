#include <iostream>

class Page {
public:
    explicit Page(int id) : id_(id) { std::cout << "open" << id_ << ' '; }

    // ~ 加类名就是析构函数。这里用一条输出代替真正的资源释放。
    ~Page() { std::cout << "close" << id_ << ' '; }

private:
    int id_;
};

int main() {
    {
        Page first{1};
        Page second{2};
    }  // 先构造的 first 最后销毁。
    std::cout << '\n';
}
