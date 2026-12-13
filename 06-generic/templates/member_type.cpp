#include <array>
#include <iostream>
#include <vector>

template<class Container>
void print_first(const Container& rows) {
    // 容器的类型要到调用时才能确定。typename 告诉编译器这里要取一个类型名。
    using Element = typename Container::value_type;
    Element first = rows.front();
    std::cout << first << '\n';
}

int main() {
    std::vector<int> ids{7, 9};
    std::array<char, 2> tags{'A', 'B'};
    print_first(ids);
    print_first(tags);
}
