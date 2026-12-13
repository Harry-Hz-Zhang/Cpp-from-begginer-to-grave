#include <iostream>

struct Position {
    int segment;
    int offset;

    Position(int s, int i) : segment(s), offset(i) {}
    explicit Position(int i) : Position(0, i) {}   // 没传段号时，交给上面的构造函数补上 0。
};

int main() {
    Position row{5};
    std::cout << row.segment << ' ' << row.offset << '\n';
}
