// 这个程序回答：编译我的时候，命令行上带了哪几个宏？
#include <iostream>

int main() {
#ifdef FROM_OPTIONS
    std::cout << "add_compile_options=有 ";
#else
    std::cout << "add_compile_options=无 ";
#endif
#ifdef FROM_FLAGS
    std::cout << "CMAKE_CXX_FLAGS=有 ";
#else
    std::cout << "CMAKE_CXX_FLAGS=无 ";
#endif
#ifdef FROM_TARGET
    std::cout << "target=有\n";
#else
    std::cout << "target=无\n";
#endif
}
