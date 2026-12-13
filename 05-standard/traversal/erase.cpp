#include <iostream>
#include <vector>

int main() {
    std::vector<int> ids{2, 7, 8, 4};
    auto it = ids.begin();
    while (it != ids.end()) {
        if (*it >= 7) {
            it = ids.erase(it); // 用返回的新位置继续检查，不跳过移过来的元素。
        } else {
            ++it;               // 只有保留当前元素时，才主动往后走。
        }
    }
    for (int id : ids) std::cout << id << '\n';
}
