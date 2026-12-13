// 这个示例回答：不用异常时，函数怎样把「成功还是失败、失败的原因」交给调用方？
#include <iostream>
#include <string>
#include <utility>

enum class Code { Ok, NotFound };

// 最小的状态类：一个错误码加一条消息。每种结果由一个静态函数来创建。
class Status {
public:
    static Status OK() { return {}; }
    static Status NotFound(std::string message) { return {Code::NotFound, std::move(message)}; }

    [[nodiscard]] bool ok() const { return code_ == Code::Ok; }
    const std::string& message() const { return message_; }

private:
    Status() = default;
    Status(Code code, std::string message) : code_(code), message_(std::move(message)) {}

    Code code_{Code::Ok};
    std::string message_;
};

Status drop_table(const std::string& name) {
    if (name != "books") return Status::NotFound("no table " + name);
    return Status::OK();
}

int main() {
    std::cout << drop_table("books").ok() << ' ';
    Status status = drop_table("cats");   // 调用方必须自己检查返回的状态。
    std::cout << status.ok() << ' ' << status.message() << '\n';
}
