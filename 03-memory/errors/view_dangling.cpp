// 这个示例故意写错，它回答：让字符串视图去看一个临时字符串，下一行还能读吗？
#include <iostream>
#include <string>
#include <string_view>

std::string make_name() {
    return "a row name that is long enough to live on the heap";
}

int main() {
    // make_name() 返回的临时字符串在这条语句的分号处销毁，name 只记住了它的地址和长度。
    std::string_view name = make_name();
    std::cout << name << '\n';
}
