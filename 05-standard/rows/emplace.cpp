// 这个示例回答：push_back 和 emplace_back 到底差在哪一步？
#include <iostream>
#include <string>
#include <utility>
#include <vector>

// 每个构造函数都打印一个词，这样屏幕上能看到哪一个被调用了。
struct Field {
    std::string name;
    Field(std::string text) : name(std::move(text)) { std::cout << "construct "; }
    Field(const Field& other) : name(other.name) { std::cout << "copy "; }
    Field(Field&& other) noexcept : name(std::move(other.name)) { std::cout << "move "; }
};

int main() {
    std::vector<Field> fields;
    fields.reserve(2);                 // 先留好位置，避免扩容时的搬动干扰观察。
    fields.push_back(Field{"price"});  // 先在外面构造一个临时对象，再把它移动进容器。
    std::cout << "| ";
    fields.emplace_back("stock");      // 把构造参数交给容器，容器直接在末尾构造。
    std::cout << '\n';
}
