// 这个示例回答：ASSIGN_OR_RETURN 这种「成功就赋值，失败就返回」的宏展开以后是什么样？
#include <iostream>
#include <optional>
#include <string>

struct Status {
    std::string message;
    bool ok() const { return message.empty(); }
};

struct DimOr {   // 最小的「状态或者值」，只装 int。
    std::optional<int> value;
    Status error;
    bool ok() const { return value.has_value(); }
    Status status() const { return error; }
    int operator*() const { return *value; }
};

#define CONCAT_INNER(a, b) a##b
#define CONCAT(a, b) CONCAT_INNER(a, b)
// 展开成三条语句：存下结果；失败就返回；成功就取出值赋给 lhs。
#define ASSIGN_OR_RETURN_IMPL(temp, lhs, expr) \
    auto temp = (expr);                        \
    if (!temp.ok()) return temp.status();      \
    lhs = *temp
// 用当前行号拼出临时变量的名字，避免同一个函数里用两次时重名。
#define ASSIGN_OR_RETURN(lhs, expr) ASSIGN_OR_RETURN_IMPL(CONCAT(result_, __LINE__), lhs, expr)

DimOr parse_dim(int raw) {
    if (raw <= 0) return {std::nullopt, Status{"bad dim"}};
    return {raw, Status{}};
}

Status with_macro(int raw) {
    ASSIGN_OR_RETURN(const int dim, parse_dim(raw));
    std::cout << "dim" << dim << ' ';
    return Status{};
}

Status expanded(int raw) {   // 宏展开以后的样子。临时变量名里的数字就是宏所在的行号。
    auto result_35 = (parse_dim(raw));
    if (!result_35.ok()) return result_35.status();
    const int dim = *result_35;
    std::cout << "dim" << dim << ' ';
    return Status{};
}

int main() {
    std::cout << with_macro(8).ok() << ' ' << with_macro(-1).message << " | ";
    std::cout << expanded(8).ok() << ' ' << expanded(-1).message << '\n';
}
