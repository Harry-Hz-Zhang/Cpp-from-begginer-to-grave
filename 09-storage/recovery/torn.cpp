// 这个示例回答：日志文件的尾部只写了一半或者中间坏了一个字节，重启时怎样认出来？
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "log_format.h"

namespace fs = std::filesystem;

// 把整个文件读进一个字符串。日志很小，这样写最容易看懂。
std::string read_all(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void report(const char* title, const fs::path& path) {
    const std::string data = read_all(path);
    const wal::Scan result = wal::scan(data);
    const int score = result.last_payload.empty() ? 0 : result.last_payload[0];
    std::cout << title << ": size=" << data.size() << " replayed=" << result.last_number << " score=" << score
              << " dropped=" << data.size() - result.valid_end << " stopped=" << result.stopped << '\n';
}

int main() {
    const fs::path path = fs::temp_directory_path() / "s09_torn.log";
    // 三条记录依次把分数改成 4、6、9。每条 17 字节，写完后文件共 51 字节。
    std::string log;
    for (int number = 1; number <= 3; ++number) {
        log += wal::encode(static_cast<std::uint64_t>(number), std::string{static_cast<char>(number == 1 ? 4 : number * 3)});
    }
    std::ofstream(path, std::ios::binary) << log;
    report("complete", path);

    // 用「把文件截短」模拟断电时第 3 条记录只写出了一部分。
    for (const std::uintmax_t size : {50U, 40U, 34U}) {
        fs::resize_file(path, size);
        report("cut", path);
    }

    // 再模拟另一种损坏：长度没变，第 2 条记录的内容被改掉了一个字节。
    log[33] = 7;
    std::ofstream(path, std::ios::binary) << log;
    report("flipped", path);
    fs::remove(path);
}
