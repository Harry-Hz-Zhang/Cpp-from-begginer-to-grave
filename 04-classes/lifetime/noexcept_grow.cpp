// 这个示例回答：移动构造函数末尾的 noexcept 去掉以后，vector 扩容时还会移动元素吗？
#include <iostream>
#include <vector>

struct Row {
    Row() = default;
    Row(const Row&) { std::cout << "copy "; }
    Row(Row&&) noexcept { std::cout << "move "; }   // noexcept 是对调用方的承诺：这个函数不会抛出异常。
};

int main() {
    std::vector<Row> rows;
    rows.reserve(2);       // 先留出恰好两个位置。
    rows.emplace_back();   // 在末尾直接构造一个 Row，不产生拷贝也不产生移动。
    rows.emplace_back();
    std::cout << "grow: ";
    rows.emplace_back();   // 位置用完了，vector 换一块更大的内存，并把两个旧元素搬过去。
    std::cout << '\n';
}
