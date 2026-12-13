// 这个示例回答：怎样写一个能给任意元组算哈希值的函数对象？（Infinity 的 MyHash 的缩小版）
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_set>
#include <utility>

struct TupleHash {
    // 第一个元素单独算，其余元素各自算出哈希值、左移一位，再用异或连起来。
    template<typename T, typename... Ts>
    static std::size_t combine(T&& first, Ts&&... rest) {
        return std::hash<std::decay_t<T>>{}(first) ^ (... ^ (std::hash<std::decay_t<Ts>>{}(rest) << 1));
    }

    // 哈希表调用的是这个函数。std::apply 把元组拆成一个个实参，交给里面的 lambda。
    template<typename Tuple>
    std::size_t operator()(const Tuple& key) const noexcept {
        return std::apply([](auto&&... elems) { return TupleHash::combine(std::forward<decltype(elems)>(elems)...); }, key);
    }
};

int main() {
    using Key = std::tuple<std::string, int>;
    std::unordered_set<Key, TupleHash> seen;
    seen.insert(Key{"books", 7});
    // 手工把 TupleHash 对这个键做的事写出来，确认两种算法得到同一个数。
    std::size_t by_hand = std::hash<std::string>{}("books") ^ (std::hash<int>{}(7) << 1);
    std::cout << seen.contains(Key{"books", 7}) << seen.contains(Key{"books", 8}) << ' '
              << (TupleHash{}(Key{"books", 7}) == by_hand) << '\n';
}
