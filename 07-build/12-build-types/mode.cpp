// 这个程序回答：编译我的时候，构建类型带来了哪些参数？
#include <iostream>

int main() {
#ifdef NDEBUG
    std::cout << "NDEBUG=有 ";   // Release 这类构建类型会加 -DNDEBUG，它让 assert 不再检查。
#else
    std::cout << "NDEBUG=无 ";
#endif
#ifdef __OPTIMIZE__
    std::cout << "优化=开\n";    // 编译器在 -O1 及以上自动定义这个宏。
#else
    std::cout << "优化=关\n";
#endif
}
