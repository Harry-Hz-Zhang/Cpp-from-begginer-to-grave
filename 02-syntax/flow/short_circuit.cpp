#include <iostream>

bool matches() {
    std::cout << "checked ";
    return true;
}

int main() {
    bool visible{false};
    // 左边为假时，无论右边是什么，整个条件都为假，因此不会调用 matches。
    if (visible && matches()) {
        std::cout << "include\n";
    } else {
        std::cout << "skip\n";
    }
}
