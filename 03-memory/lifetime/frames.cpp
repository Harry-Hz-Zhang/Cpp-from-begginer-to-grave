#include <iostream>

void visit(int level) {
    std::cout << "in" << level << ' ';
    if (level > 0) {
        visit(level - 1);   // 当前调用留在这里等，下一次调用得到自己的 level。
    }
    std::cout << "out" << level << ' ';
}

int main() {
    visit(2);
    std::cout << "done\n";
}
