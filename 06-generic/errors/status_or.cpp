// 这个示例回答：函数成功时要返回一个值、失败时要返回原因，返回类型怎样写？错误怎样一层层往上交？
#include <iostream>
#include <optional>
#include <string>
#include <utility>

struct Status {
    std::string message;   // 空字符串表示成功。
    bool ok() const { return message.empty(); }
};

// 最小的「状态或者值」：要么装着一个 T，要么装着一个出错的 Status。
template<class T>
class StatusOr {
public:
    StatusOr(T value) : value_(std::move(value)) {}
    StatusOr(Status status) : status_(std::move(status)) {}
    bool ok() const { return value_.has_value(); }
    const Status& status() const { return status_; }
    T& operator*() { return *value_; }

private:
    std::optional<T> value_;
    Status status_;
};

StatusOr<int> parse_dim(const std::string& text) {
    if (text.empty()) return Status{"empty dim"};
    return std::stoi(text);
}

StatusOr<int> buffer_bytes(const std::string& text) {
    StatusOr<int> dim = parse_dim(text);
    if (!dim.ok()) return dim.status();   // 下层失败：把它的错误原样交给上层，自己不再往下做。
    return *dim * 4;                      // 下层成功：用星号取出值，继续计算。
}

int main() {
    StatusOr<int> good = buffer_bytes("8");
    StatusOr<int> bad = buffer_bytes("");
    std::cout << good.ok() << ' ' << *good << ' ' << bad.ok() << ' ' << bad.status().message << '\n';
}
