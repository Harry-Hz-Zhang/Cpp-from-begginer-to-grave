// 这个示例回答：怎样用标准库创建目录、拼路径、列出目录里的文件？
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;   // 给很长的命名空间起一个短名字。

int main() {
    const fs::path dir = fs::temp_directory_path() / "s05_directory_demo";
    std::error_code ec;                              // 出错的原因会写进这个变量，而不是抛出异常。
    fs::remove_all(dir, ec);                         // 先清掉上一次运行可能留下的内容。

    fs::create_directories(dir / "segments", ec);    // 斜杠用来拼路径。中间缺的目录会一起建好。
    std::cout << (ec ? "failed" : "created") << ' ';

    std::ofstream(dir / "segments" / "wal-1.log") << "x";   // 建一个只有一个字节的文件。
    int logs = 0;
    for (const auto& entry : fs::directory_iterator(dir / "segments", ec)) {
        if (entry.path().extension() == ".log") ++logs;      // 只数扩展名是 .log 的文件。
    }
    std::cout << logs << ' ' << fs::exists(dir / "missing") << ' ';

    fs::remove_all(dir, ec);                         // 连同里面的文件一起删除。
    std::cout << fs::exists(dir) << '\n';
}
