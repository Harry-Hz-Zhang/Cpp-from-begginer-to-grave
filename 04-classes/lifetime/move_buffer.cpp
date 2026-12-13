// 这个示例回答：移动构造和移动赋值的函数体里到底写了什么，移动之后原对象还剩什么？
#include <iostream>
#include <utility>

class Buffer {
public:
    Buffer() : data_(new int[3]{1, 2, 3}) {}
    ~Buffer() { delete[] data_; }   // 对空指针执行 delete[] 是允许的，什么也不做。

    Buffer(const Buffer&) = delete;              // 本例只观察移动，先禁止复制。
    Buffer& operator=(const Buffer&) = delete;

    // 移动构造：不申请新内存，只把对方保存的地址抄过来，再把对方改成空指针。
    Buffer(Buffer&& other) noexcept : data_(other.data_) { other.data_ = nullptr; }

    // 移动赋值：左边的对象原来有自己的内存，要先归还，再接手对方的地址。
    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {   // 自己移动给自己时什么都不做。
            delete[] data_;
            data_ = other.data_;
            other.data_ = nullptr;
        }
        return *this;
    }

    const int* data() const { return data_; }

private:
    int* data_;
};

int main() {
    Buffer a;
    const int* place = a.data();   // 记下堆上数组的地址。
    Buffer b = std::move(a);       // 移动构造。
    std::cout << (b.data() == place) << ' ' << (a.data() == nullptr) << ' ';
    Buffer c;
    c = std::move(b);              // 移动赋值。
    std::cout << (c.data() == place) << ' ' << (b.data() == nullptr) << ' ' << c.data()[0] << '\n';
}
