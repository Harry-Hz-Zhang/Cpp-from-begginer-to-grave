// 这个示例回答：调用 fwrite 之后，字节是不是已经在文件里了？fflush 和 fsync 各管哪一段？
#include <cstdio>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <unistd.h>

#include "log_format.h"

namespace fs = std::filesystem;

// 请求操作系统把这个文件的数据真正写到存储设备上。成功时返回 true。
bool sync_to_disk(std::FILE* file) {
    const int fd = fileno(file);  // 取出这个文件在操作系统那里的编号，叫文件描述符。
#ifdef F_FULLFSYNC
    return fcntl(fd, F_FULLFSYNC) == 0;  // macOS 上 fsync 不保证写穿磁盘自己的缓存，要用这个请求。
#else
    return fsync(fd) == 0;
#endif
}

int main() {
    const fs::path path = fs::temp_directory_path() / "s09_durable.log";
    std::FILE* log = std::fopen(path.c_str(), "wb");
    if (!log) {
        std::perror("fopen");
        return 1;
    }
    const std::string record = wal::encode(1, std::string{static_cast<char>(4)});

    // 第一步：fwrite 只把 17 个字节放进本程序里为这个文件准备的缓冲区。
    if (std::fwrite(record.data(), 1, record.size(), log) != record.size()) {
        std::perror("fwrite");
        return 1;
    }
    std::cout << "after fwrite: file has " << fs::file_size(path) << " bytes\n";

    // 第二步：fflush 把缓冲区里的字节交给操作系统。别的程序这时才能在文件里读到它们。
    if (std::fflush(log) != 0) {
        std::perror("fflush");
        return 1;
    }
    std::cout << "after fflush: file has " << fs::file_size(path) << " bytes\n";

    // 第三步：请求操作系统把它缓存里的这些字节写到存储设备上。断电也不会丢的保证从这里开始。
    const bool synced = sync_to_disk(log);
    std::cout << "after sync: file has " << fs::file_size(path) << " bytes, synced=" << synced << '\n';

    std::fclose(log);
    fs::remove(path);
}
