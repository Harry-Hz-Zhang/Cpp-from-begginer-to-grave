// 这个示例回答：想用自己的结构体当哈希表的键，需要补上哪两样东西？
#include <cstddef>
#include <functional>
#include <iostream>
#include <unordered_map>

struct RowId {
    int segment;
    int offset;
    // 第一样：相等比较。哈希表找到桶以后，用它确认是不是同一个键。
    bool operator==(const RowId& other) const = default;
};

// 第二样：哈希函数对象。它把一个 RowId 算成一个整数，哈希表用这个整数决定去哪个桶里找。
struct RowIdHash {
    std::size_t operator()(const RowId& id) const noexcept {
        std::hash<int> hasher{};                   // 标准库已经会给 int 算哈希值。
        std::size_t high = hasher(id.segment);     // 像调用函数一样使用这个对象。
        std::size_t low = std::hash<int>{}(id.offset);   // 把上面两步写成一行：先造对象，立刻调用。
        return high ^ (low << 1);                  // 用异或把两个哈希值合成一个。
    }
};

int main() {
    // 第三个模板实参告诉哈希表用哪个类型来算哈希值。
    std::unordered_map<RowId, float, RowIdHash> distances;
    distances[RowId{2, 7}] = 1.5f;
    std::cout << distances.count(RowId{2, 7}) << ' ' << distances.count(RowId{2, 8}) << '\n';
}
