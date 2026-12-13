// 这个示例回答：static 写在三个不同的位置，分别是什么意思？
#include <iostream>

// 位置一：函数前面。这个函数只在当前源文件里可见，别的源文件可以有同名函数。
static int twice(int x) { return x * 2; }

int next_id() {
    static int last{0};   // 位置二：局部变量前面。它只初始化一次，函数返回后值还留着。
    return ++last;
}

struct Page {
    // 位置三：类的成员前面。它属于整个类，调用时不需要先有一个对象。
    static int size_kb() { return 4; }
};

int main() {
    next_id();
    next_id();
    std::cout << twice(5) << ' ' << next_id() << ' ' << Page::size_kb() << '\n';
}
