#include <iostream>
#include <map>

int main() {
    std::map<int, int> counts{{7, 1}};
    for (auto& [id, count] : counts) {
        ++count;  // 直接修改这一项的值，键 id 保持不变。
    }
    const auto& [id, count] = *counts.begin();
    std::cout << id << ' ' << count << '\n';
}
