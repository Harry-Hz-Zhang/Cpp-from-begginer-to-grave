// 这个示例回答：怎样手写拷贝构造和拷贝赋值，让两个对象各自拥有一块内存？
#include <iostream>

class Buffer {
public:
    Buffer() : data_(new int[3]{1, 2, 3}) {}
    ~Buffer() { delete[] data_; }

    // 拷贝构造：新对象先申请自己的一块内存，再把三个数逐个复制过去。这叫深拷贝。
    Buffer(const Buffer& other) : data_(new int[3]) {
        for (int i = 0; i < 3; ++i) data_[i] = other.data_[i];
    }

    // 拷贝赋值：左边的对象早已有自己的内存，所以只复制内容，不复制地址。
    Buffer& operator=(const Buffer& other) {
        for (int i = 0; i < 3; ++i) data_[i] = other.data_[i];
        return *this;
    }

    int* data() { return data_; }

private:
    int* data_;
};

int main() {
    Buffer a;
    Buffer b = a;        // 这次调用的是上面手写的拷贝构造。
    b.data()[0] = 9;
    std::cout << a.data()[0] << ' ' << b.data()[0] << ' ' << (a.data() == b.data()) << '\n';
}
