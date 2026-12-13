// 这个示例回答：函数前面的双方括号 [[nodiscard]] 起什么作用？
#include <iostream>

// [[nodiscard]] 是给编译器看的标记：调用者如果丢掉返回值，编译器就发出警告。
[[nodiscard]] bool save(int row) {
    return row >= 0;   // 返回 false 表示保存失败。
}

int main() {
    bool ok = save(7);
    // save(-1);       // 去掉开头的 //：返回值没人接，编译器会警告这次失败可能被漏掉。
    [[maybe_unused]] int spare{0};   // [[maybe_unused]] 告诉编译器：这个变量暂时没用到，不必警告。
    std::cout << ok << '\n';
}
