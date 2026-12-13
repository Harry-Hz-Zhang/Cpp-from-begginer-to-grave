#include <iostream>

class Cell {
public:
    int& value() { return number_; }             // 普通对象可以借出可写引用。
    const int& value() const { return number_; } // 只读对象只能借出只读引用。

private:
    int number_{7};
};

int main() {
    Cell cell;
    const Cell& reader = cell;
    std::cout << reader.value() << ' ';
    cell.value() = 9;          // 返回的是原成员的引用，赋值会直接写回成员。
    std::cout << reader.value() << '\n';
}
