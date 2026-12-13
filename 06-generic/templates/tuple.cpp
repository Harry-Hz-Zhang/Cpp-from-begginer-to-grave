#include <iostream>
#include <string>
#include <tuple>

void describe(const std::string& name, int id) {
    std::cout << name << ' ' << id << '\n';
}

int main() {
    std::tuple<std::string, int> key{"books", 7};
    describe(std::get<0>(key), std::get<1>(key));
    std::apply(describe, key); // 按顺序拆开元组，传给同一个函数。
}
