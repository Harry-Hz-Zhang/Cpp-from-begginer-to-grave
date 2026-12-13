#include <iostream>

class Cell {
public:
    int read() const {
        ++reads_;  // 只修改统计次数。
        return value_;
    }
    int reads() const { return reads_; }

private:
    int value_{7};
    mutable int reads_{0};  // 即使通过只读对象，也允许修改这一项。
};

int main() {
    const Cell cell;
    std::cout << cell.read() << ' ' << cell.read() << ' ' << cell.reads() << '\n';
}
