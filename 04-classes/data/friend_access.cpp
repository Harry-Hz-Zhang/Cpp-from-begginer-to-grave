#include <iostream>

class Buffer {
    friend class Handle;  // Buffer 允许 Handle 的成员函数访问自己的私有成员。

private:
    int row_{7};
};

class Handle {
public:
    int read(const Buffer& buffer) const {
        return buffer.row_;
    }
};

int main() {
    Buffer buffer;
    Handle handle;
    std::cout << handle.read(buffer) << '\n';
}
