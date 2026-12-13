// 这个示例回答：把「要执行的操作」当参数传进来，除了 std::function 还能怎么写？
#include <functional>
#include <iostream>

// 写法一：模板参数。Fn 是什么类型由调用方决定，函数、函数对象、lambda 都能接。
template<class Fn>
int apply_twice(const Fn& fn, int x) {
    return fn(fn(x));
}

// 写法二：std::function。形参类型是固定的，它在内部把各种可调用对象包装成同一种类型。
int apply_twice_erased(const std::function<int(int)>& fn, int x) {
    return fn(fn(x));
}

int add_one(int x) { return x + 1; }
struct AddThree {
    int operator()(int x) const { return x + 3; }
};

int main() {
    auto twice = [](int x) { return x * 2; };
    std::cout << apply_twice(add_one, 1) << ' ' << apply_twice(AddThree{}, 1) << ' '
              << apply_twice(twice, 1) << ' ' << apply_twice_erased(twice, 1) << '\n';
}
