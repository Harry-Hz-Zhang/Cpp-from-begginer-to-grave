// 这个示例回答：模板参数写成「一个普通参数加一个参数包」时，折叠表达式怎样展开？
#include <iostream>

// First 接住第一个实参，Rest 接住剩下的全部。
template<class First, class... Rest>
unsigned mix(First first, Rest... rest) {
    // (... ^ 式子) 是没有初始值的折叠：先对包里的每一项算出 (项 << 1)，再用 ^ 从左到右连起来。
    return first ^ (... ^ (rest << 1));
}

int main() {
    // 把 mix(1u, 2u, 3u) 手工展开，就是右边这个不含省略号的式子。
    std::cout << mix(1u, 2u, 3u) << ' ' << (1u ^ ((2u << 1) ^ (3u << 1))) << '\n';
}
