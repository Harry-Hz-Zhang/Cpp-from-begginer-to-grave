// 这个示例回答：怎样自己定义一个概念，要求类型「必须有 size() 成员函数」？
#include <concepts>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

// requires 表达式列出要求：对一个 T 类型的对象调用 size() 必须能通过编译，
// 并且返回值能转换成 std::size_t。
template<class T>
concept Sized = requires(const T& value) {
    { value.size() } -> std::convertible_to<std::size_t>;
};

// 用法一：把概念写在原来写 class 的位置上。
template<Sized T>
std::size_t count(const T& rows) { return rows.size(); }

// 用法二：模板头后面跟一个 requires 子句，效果相同。
template<class T>
    requires Sized<T>
bool is_empty(const T& rows) { return rows.size() == 0; }

int main() {
    std::cout << count(std::vector<int>{8, 9}) << ' ' << count(std::string{"cat"}) << ' '
              << is_empty(std::vector<int>{}) << ' ' << Sized<int> << '\n';   // 概念本身可以当布尔值用。
}
