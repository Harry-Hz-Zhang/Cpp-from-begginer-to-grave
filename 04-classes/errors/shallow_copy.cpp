// 这个示例故意写错，它回答：一个自己管理内存的类，使用编译器默认生成的拷贝会发生什么？
#include <iostream>

class Buffer {
public:
    Buffer() : data_(new int[3]{1, 2, 3}) {}   // 构造时申请一块能放三个整数的内存。
    ~Buffer() { delete[] data_; }               // 析构时归还这块内存。
    int* data() { return data_; }

private:
    int* data_;
};

int main() {
    Buffer a;
    Buffer b = a;        // 默认的拷贝构造只把指针里的地址抄了一份，这叫浅拷贝。
    b.data()[0] = 9;
    std::cout << a.data()[0] << ' ' << b.data()[0] << ' ' << (a.data() == b.data()) << std::endl;
}   // b 先析构，释放数组。a 再析构，对同一个地址第二次执行 delete[]。
