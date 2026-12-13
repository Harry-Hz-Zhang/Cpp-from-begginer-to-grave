#include <iostream>
#include <set>

int main() {
    std::set<int> ids{9, 2, 9};
    ids.insert(5);
    // 每轮取出下一个编号，重复的 9 只出现一次。
    for (auto id : ids) {
        std::cout << id << ' ';
    }
    std::cout << '\n';
}
