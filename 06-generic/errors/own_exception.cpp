// 这个示例回答：怎样定义自己的异常类型？为什么有的函数调用其实是在抛异常？
#include <exception>
#include <iostream>
#include <string>
#include <utility>

// 自己的异常类继承 std::exception，并重写 what() 返回错误消息。
class StorageError : public std::exception {
public:
    explicit StorageError(std::string message) : message_(std::move(message)) {}
    const char* what() const noexcept override { return message_.c_str(); }

private:
    std::string message_;
};

// 把抛出动作包在一个普通函数里。[[noreturn]] 告诉编译器：这个函数不会正常返回。
[[noreturn]] void fail(const std::string& message) {
    throw StorageError("storage: " + message);
}

int read_page(int id) {
    if (id < 0) fail("bad page id");   // 看起来是普通的函数调用，实际上会抛出异常。
    return id * 2;
}

int main() {
    try {
        std::cout << read_page(4) << ' ';
        std::cout << read_page(-1) << ' ';   // 这一行抛出异常，后面的打印不会执行。
    } catch (const StorageError& error) {
        std::cout << error.what() << '\n';
    }
}
