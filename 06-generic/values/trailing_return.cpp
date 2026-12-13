// 这个示例回答：auto f() -> int 这种把返回类型写在后面的写法是什么意思？
#include <iostream>

// 尾置返回类型：开头写 auto 占位，真正的返回类型写在箭头后面。和 int add(int a, int b) 完全等价。
auto add(int a, int b) -> int { return a + b; }

// 它真正有用的场合：返回类型要用到形参。写在后面时，a 和 b 已经声明过了。
template<class A, class B>
auto multiply(A a, B b) -> decltype(a * b) { return a * b; }

// 只写 auto、不写箭头：让编译器根据 return 语句自己推断返回类型。
auto twice(int x) { return x * 2; }

int main() {
    std::cout << add(3, 4) << ' ' << multiply(2, 1.5) << ' ' << twice(4) << '\n';
}
