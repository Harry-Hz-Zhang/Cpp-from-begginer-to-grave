// 这个示例回答：多行宏为什么要包在 do { } while (false) 里？
#include <iostream>

// 行尾的反斜杠表示宏定义延续到下一行。这个宏展开成两条独立的语句。
#define PRINT_TWICE_BAD(text)  \
    std::cout << text << ' ';  \
    std::cout << text << ' '

// do { } while (false) 只执行一次，它把两条语句包成了一条。
#define PRINT_TWICE(text)          \
    do {                           \
        std::cout << text << ' ';  \
        std::cout << text << ' ';  \
    } while (false)

int main() {
    bool verbose{false};
    // 不带花括号的 if 只管紧跟着的一条语句。宏的第二条语句不受 if 控制，照样执行。
    if (verbose) PRINT_TWICE_BAD("bad");
    // 包装以后整个宏是一条语句，if 能管住它，后面还能正常接 else。
    if (verbose) PRINT_TWICE("good");
    else std::cout << "quiet";
    std::cout << '\n';
}
