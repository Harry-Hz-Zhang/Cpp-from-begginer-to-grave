// 这个示例回答：static_cast、const_cast、reinterpret_cast 各自能做什么转换？
#include <cstdint>
#include <iostream>

int main() {
    // static_cast：在数值类型之间转换，值会按规则重新计算。3.75 变成 3。
    int whole = static_cast<int>(3.75);

    // const_cast：只去掉只读限定，不改变值。原变量 row 本身可写，所以这次写入是合法的。
    int row{7};
    const int& reader = row;
    const_cast<int&>(reader) = 9;

    // reinterpret_cast：一个字节都不改，只是换一种类型去看同一段内存。
    std::uint32_t number{0x41424344};
    const char* bytes = reinterpret_cast<const char*>(&number);

    std::cout << whole << ' ' << row << ' ';
    std::cout << bytes[0] << bytes[1] << bytes[2] << bytes[3] << '\n';
}
