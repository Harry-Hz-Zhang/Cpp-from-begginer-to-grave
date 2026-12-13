// 这个示例回答：怎样从文件名 "wal-000042.log" 里取出中间的序号？
#include <cstddef>
#include <iostream>
#include <string>

int main() {
    std::string name{"wal-000042.log"};
    std::cout << name.starts_with("wal-") << ' ';   // 问它是不是以这段文字开头。

    std::size_t dot = name.rfind('.');              // 从右往左找点号，得到它的下标 10。
    std::string digits = name.substr(4, dot - 4);   // 从下标 4 开始，取 6 个字符。
    std::cout << digits << ' ' << std::stoi(digits) << ' ';   // stoi 把数字文字转成整数。

    // 找不到时返回特殊值 npos。使用查找结果之前，必须先和它比较。
    std::cout << (name.find('#') == std::string::npos) << '\n';
}
