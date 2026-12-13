// 这个头文件回答：别的文件想使用 Counter 时，至少需要知道哪些信息？
#pragma once   // 包含保护：同一个源文件里即使多次包含本文件，内容也只展开一次。

class Counter {
public:
    void add();        // 这里只有声明：函数叫什么、要什么参数、返回什么。
    int size() const;

private:
    int rows_{0};      // 数据成员必须写在这里，因为使用者要靠它知道一个 Counter 占多大。
};
