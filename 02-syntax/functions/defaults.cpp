#include <iostream>

// 搜索结果默认只取前 10 行。调用方也可以自己给出上限。
int result_count(int matches, int limit = 10) {
    // 问号前面是条件。如果条件成立，返回 matches，否则返回 limit。
    return matches < limit ? matches : limit;
}

int main() {
    std::cout << result_count(20) << ' ' << result_count(20, 3) << '\n';
}
