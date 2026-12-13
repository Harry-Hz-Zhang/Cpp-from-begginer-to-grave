#include <iostream>

int main() {
    bool deleted{false};
    int group{7};
    int wanted{7};

    // ! 表示取反，&& 要求左右两个条件同时成立。== 比较两个值是否相等。
    if (!deleted && group == wanted) {
        std::cout << "include\n";
    } else {
        std::cout << "skip\n";
    }
}
