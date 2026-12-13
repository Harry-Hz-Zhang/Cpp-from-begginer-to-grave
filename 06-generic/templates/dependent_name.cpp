// 这个示例回答：模板里的 typename 什么时候不能省？
#include <iostream>
#include <string>
#include <vector>

template<class Container>
void print_first(const Container& rows) {
    // Container 是什么要到调用时才知道，编译器无法确定 value_type 是类型还是成员变量。
    // typename 明确告诉它：双冒号右边的名字是一个类型。
    typename Container::value_type first = rows.front();
    std::cout << first << ' ';
}

int main() {
    print_first(std::vector<int>{7, 9});
    print_first(std::vector<std::string>{"cat"});
    std::cout << '\n';
}
