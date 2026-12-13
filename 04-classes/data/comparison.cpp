#include <iostream>

struct RowId {
    int segment;  // 数据段的编号。
    int offset;   // 这行数据在段内的位置。

    // C++20 可以让编译器按成员逐项判等。右侧参数通过只读引用传入。
    bool operator==(const RowId& other) const = default;
};

int main() {
    RowId a{2, 7};
    RowId b{2, 7};
    RowId c{3, 7};
    std::cout << (a == b) << ' ' << (a == c) << '\n';
}
