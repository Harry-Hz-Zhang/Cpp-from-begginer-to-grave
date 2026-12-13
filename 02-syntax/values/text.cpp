#include <iostream>
#include <string>

int main() {
    std::string name{"row"};  // 双引号表示字符串字面量，name 保存一份可修改的文字。
    name += '7';              // 这里把一个字符追加到末尾。
    // 下标从 0 开始。size() 统计 char 的个数，中文在 UTF-8 下常占多个字节。
    std::cout << name << ' ' << name.size() << ' ' << name[0] << '\n';
}
