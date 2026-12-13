#include <iostream>
#include <stdexcept>

struct Page {
    ~Page() { std::cout << "release "; }
};

void read_page() {
    Page page;
    throw std::runtime_error("caught"); // 模拟这次读取失败。
}

int main() {
    try {
        read_page();
    } catch (const std::runtime_error& error) {
        std::cout << error.what() << '\n';
    }
}
