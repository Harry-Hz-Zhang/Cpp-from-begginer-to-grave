// 这个示例回答：在哈希表里找到一项以后，怎样读它的键和值？怎样只查不改？
#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    std::unordered_map<std::string, int> columns{{"price", 1}};

    auto pos = columns.find("price");
    if (pos != columns.end()) {
        // 迭代器指向一对值。箭头后面的 first 是键，second 是值。
        std::cout << pos->first << '=' << pos->second << ' ';
    }
    // contains 只回答有没有，不会像方括号那样悄悄新建一项。
    std::cout << columns.contains("title") << ' ';
    // at 读取已有的键。键不存在时它会抛出异常，而不是新建。
    std::cout << columns.at("price") << ' ';
    columns.erase("price");
    std::cout << columns.size() << '\n';
}
