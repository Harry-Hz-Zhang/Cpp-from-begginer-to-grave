// 这个示例故意写错，它回答：对象已经释放以后，再通过旧地址去读会发生什么？
#include <iostream>

int main() {
    int* row = new int{7};
    delete row;                  // 堆上的整数在这里已经归还。
    std::cout << *row << '\n';   // row 仍然保存着旧地址，它现在是一个悬空指针。
}
