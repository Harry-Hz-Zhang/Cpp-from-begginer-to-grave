// 这个示例回答：函数一次返回两个值时，调用方怎样分别给它们起名字？
#include <iostream>
#include <utility>

struct Hit {
    int id;
    float distance;
};

// return 后面的花括号会按函数的返回类型构造对象。这里构造的是 Hit{7, 0.5f}。
Hit nearest() { return {7, 0.5f}; }

// 用 pair 同时返回「行号」和「是否成功」。
std::pair<int, bool> insert_row(int id) { return {id, id >= 0}; }

int main() {
    auto [id, distance] = nearest();   // 结构化绑定：按成员的声明顺序依次起名。
    auto [row, ok] = insert_row(3);    // 对 pair 也一样，first 叫 row，second 叫 ok。
    std::cout << id << ' ' << distance << ' ' << row << ' ' << ok << '\n';
}
