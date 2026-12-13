// 这个示例回答：怎样让自己定义的类型也能用小于号比较？
#include <iostream>

struct RowId {
    int segment;  // 数据段的编号。
    int offset;   // 这行数据在段内的位置。

    // 写 a < b 时，编译器会调用 a.operator<(b)。函数体里的规则完全由我们决定。
    bool operator<(const RowId& other) const {
        if (segment != other.segment) return segment < other.segment;   // 先比段号。
        return offset < other.offset;                                   // 段号相同再比偏移量。
    }
};

int main() {
    RowId a{2, 7};
    RowId b{3, 1};
    std::cout << (a < b) << ' ' << (b < a) << ' ' << (a < a) << '\n';
}
