// 这个示例回答：怎样通过特化 std::hash，让哈希表直接认识自己的结构体？
#include <cstddef>
#include <functional>
#include <iostream>
#include <unordered_set>

struct RowId {
    int segment;
    int offset;
    bool operator==(const RowId&) const = default;
};

// 标准库的 std::hash 是一个类模板。这里为 RowId 写一个全特化，告诉它怎样算哈希值。
template<>
struct std::hash<RowId> {
    std::size_t operator()(const RowId& id) const noexcept {
        return std::hash<int>{}(id.segment) ^ (std::hash<int>{}(id.offset) << 1);
    }
};

int main() {
    std::unordered_set<RowId> seen;   // 不用再写第二个模板实参，哈希表默认使用 std::hash<RowId>。
    seen.insert({2, 7});
    std::cout << seen.contains({2, 7}) << seen.contains({2, 8}) << '\n';
}
