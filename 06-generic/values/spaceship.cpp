// 这个示例回答：想让自己的结构体支持全部六种比较，最少要写几行？
#include <compare>
#include <iostream>

struct RowId {
    int segment;
    int offset;
    // 三路比较运算符。= default 让编译器按成员的声明顺序逐个比较：先比 segment，相同再比 offset。
    // 有了这一行，<、<=、>、>=、==、!= 六种比较全部可用。
    auto operator<=>(const RowId&) const = default;
};

int main() {
    RowId a{1, 9};
    RowId b{2, 0};
    std::cout << (a < b) << (a == b) << (a >= b) << ' ';
    // a <=> b 的结果可以和 0 比较：小于 0 表示 a 在前，等于 0 表示相等，大于 0 表示 a 在后。
    std::cout << ((a <=> b) < 0) << '\n';
}
