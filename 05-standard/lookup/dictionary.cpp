#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    std::unordered_map<std::string, int> columns{{"price", 1}};
    // end() 表示越过最后一个元素的位置，不能从那里取值。
    auto pos = columns.find("title");
    std::cout << (pos == columns.end()) << ' ';
    std::cout << columns["title"] << ' ' << columns.size() << '\n';
}
