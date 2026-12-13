#include <iostream>

int* create_row() {
    int* local = new int{7};  // 动态创建一个整数。局部变量 local 只保存它的地址。
    return local;             // 返回的是地址的副本，函数结束时整数还活着。
}

int main() {
    int* row = create_row();
    std::cout << "row=" << *row << '\n';
    delete row;               // 这个例子由调用方负责释放。之后不能再读取 *row。
}
