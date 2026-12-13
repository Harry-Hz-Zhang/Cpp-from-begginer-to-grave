// 这个示例回答：重启时发现日志尾部有半条记录，程序接下来该做哪三件事？
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "log_format.h"

namespace fs = std::filesystem;

std::string read_all(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

int main() {
    const fs::path path = fs::temp_directory_path() / "s09_recover.log";
    // 上一次运行：前两条记录完整，第 3 条写了 10 个字节时断电。
    const std::string third = wal::encode(3, std::string{static_cast<char>(9)});
    std::ofstream(path, std::ios::binary)
        << wal::encode(1, std::string{static_cast<char>(4)}) << wal::encode(2, std::string{static_cast<char>(6)})
        << third.substr(0, 10);

    // 第一件事：从头扫描，找到最后一条完整记录，把分数恢复出来。
    const wal::Scan found = wal::scan(read_all(path));
    std::cout << "restart: size=" << fs::file_size(path) << " replayed=" << found.last_number
              << " score=" << static_cast<int>(found.last_payload[0]) << '\n';

    // 第二件事：把文件截短到最后一条完整记录的末尾。不截短的话，新记录会接在半条垃圾后面。
    fs::resize_file(path, found.valid_end);
    std::cout << "truncated: size=" << fs::file_size(path) << '\n';

    // 第三件事：从下一个序号继续追加。std::ios::app 表示每次写入都接在文件末尾。
    std::ofstream(path, std::ios::binary | std::ios::app) << wal::encode(found.last_number + 1, std::string{static_cast<char>(9)});
    const wal::Scan again = wal::scan(read_all(path));
    std::cout << "appended: size=" << fs::file_size(path) << " replayed=" << again.last_number
              << " score=" << static_cast<int>(again.last_payload[0]) << '\n';
    fs::remove(path);
}
