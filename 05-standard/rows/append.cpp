#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
    // 一项结果由列名和整数值组成。
    using Field = std::pair<std::string, int>;
    std::vector<Field> fields;
    fields.push_back(Field{"price", 7}); // 先构造一对值，再交给容器。
    fields.emplace_back("stock", 3);    // 把两个构造参数直接交给容器。

    std::cout << fields.front().first << ' ' << fields.front().second << '\n';
    std::cout << fields.back().first << ' ' << fields.back().second << '\n';
}
