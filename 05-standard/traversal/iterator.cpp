#include <iostream>
#include <vector>

int main() {
    std::vector<int> ids{2, 4, 6};
    int total = 0;
    // it 表示当前位置。走到尾后位置时，循环就结束了。
    for (auto it = ids.begin(); it != ids.end(); ++it) {
        total += *it; // 读取这个位置上的编号。
        std::cout << "id=" << *it << " total=" << total << '\n';
    }
}
