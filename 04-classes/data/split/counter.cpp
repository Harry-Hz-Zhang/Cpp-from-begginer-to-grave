// 这个源文件回答：Counter 的成员函数具体怎么做？
#include "counter.h"

// 函数名前面的 Counter:: 说明这是 Counter 类的成员函数。
// 不写这个前缀，编译器会把它当成一个与 Counter 无关的普通函数。
void Counter::add() { ++rows_; }

int Counter::size() const { return rows_; }
