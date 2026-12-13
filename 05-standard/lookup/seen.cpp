// 这个示例回答：只想知道某个编号有没有出现过，用什么容器最直接？
#include <iostream>
#include <unordered_set>

int main() {
    std::unordered_set<int> seen;
    bool first = seen.insert(7).second;    // insert 返回一对值，second 表示这次是否真的放进去了。
    bool again = seen.insert(7).second;    // 7 已经在里面，这次不会重复放。
    std::cout << first << again << ' ' << seen.contains(7) << seen.contains(8) << ' ';
    seen.erase(7);
    std::cout << seen.size() << '\n';
}
