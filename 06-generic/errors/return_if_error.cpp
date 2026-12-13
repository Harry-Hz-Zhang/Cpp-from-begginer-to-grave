// 这个示例回答：RETURN_IF_ERROR 这种宏展开以后是什么样的普通代码？
#include <iostream>
#include <string>

struct Status {
    std::string message;                       // 空字符串表示成功。
    bool ok() const { return message.empty(); }
};

// 反斜杠表示宏定义延续到下一行。do { } while (false) 让整段展开结果像一条普通语句。
#define RETURN_IF_ERROR(expr)              \
    do {                                   \
        Status status_ = (expr);           \
        if (!status_.ok()) return status_; \
    } while (false)

Status check(int row) {
    if (row < 0) return Status{"negative row"};
    return Status{};
}

Status insert_with_macro(int row) {
    RETURN_IF_ERROR(check(row));   // 这一行里藏着一个 return。
    std::cout << "insert" << row << ' ';
    return Status{};
}

// 下面是预处理器展开宏之后，编译器真正看到的函数体。
Status insert_expanded(int row) {
    do {
        Status status_ = (check(row));
        if (!status_.ok()) return status_;
    } while (false);
    std::cout << "insert" << row << ' ';
    return Status{};
}

int main() {
    std::cout << insert_with_macro(7).ok() << ' ' << insert_with_macro(-1).message << " | ";
    std::cout << insert_expanded(7).ok() << ' ' << insert_expanded(-1).message << '\n';
}
