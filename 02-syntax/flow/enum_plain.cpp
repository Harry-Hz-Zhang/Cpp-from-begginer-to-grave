// 这个示例回答：enum 和 enum class 有什么区别，枚举怎样和整数互相转换？
#include <cstdint>
#include <iostream>

// 旧式枚举：选项名直接落在外面，还会悄悄变成整数。
enum Color { Red, Green };
// enum class：选项名收在类型里面。冒号后面指定用哪种整数保存，等号给选项指定数值。
enum class RecordType : std::uint8_t { Insert = 1, Delete = 7 };

int main() {
    int plain = Green;                                // 旧式枚举可以直接当整数用，这里得到 1。
    // int bad = RecordType::Delete;                  // enum class 不会悄悄变成整数，去掉 // 会报错。
    int code = static_cast<int>(RecordType::Delete);  // 必须明说，才能得到 7。
    RecordType back = static_cast<RecordType>(1);     // 从整数转回枚举也要明说。
    std::cout << plain << ' ' << code << ' ' << (back == RecordType::Insert) << ' ';
    std::cout << sizeof(RecordType) << '\n';          // 指定了 uint8_t，所以只占 1 个字节。
}
