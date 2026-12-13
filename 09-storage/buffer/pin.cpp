#include <iostream>

// 每个借用对象从创建到销毁，只负责记录一次借用。
class Pin {
public:
    explicit Pin(int& users) : users_(users) { ++users_; }
    ~Pin() { --users_; }

    // 这个练习只通过构造函数登记借用。复制对象会漏记一次，所以禁止复制。
    Pin(const Pin&) = delete;

private:
    int& users_;
};

int main() {
    int users = 0;
    {
        Pin first{users};
        std::cout << "users=" << users;
        {
            Pin second{users};
            std::cout << ' ' << users;
        } // second 在这里归还借用，first 还在。
        std::cout << ' ' << users;
    }
    std::cout << ' ' << users << '\n';
}
