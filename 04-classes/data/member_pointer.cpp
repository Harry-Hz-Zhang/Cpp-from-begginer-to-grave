#include <iostream>

struct Hit {
    int row;
};

int main() {
    Hit hit{7};
    Hit* p = &hit;
    std::cout << hit.row << ' ';
    p->row = 8;       // 先找到 p 指向的对象，再修改它的 row。
    std::cout << (*p).row << ' ' << hit.row << '\n';
}
