// 这个示例回答：保存新的检查点时，怎样保证读到的要么是完整的旧文件，要么是完整的新文件？
#include <cstdio>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

// 把一份检查点完整写进 path，并且同步到存储设备。
bool write_synced(const fs::path& path, const std::string& text) {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (!file) {
        return false;
    }
    const bool ok = std::fwrite(text.data(), 1, text.size(), file) == text.size()
        && std::fflush(file) == 0 && fsync(fileno(file)) == 0;
    return std::fclose(file) == 0 && ok;
}

std::string read_line(const fs::path& path) {
    std::ifstream in(path);
    std::string line;
    std::getline(in, line);
    return line;
}

int main() {
    const fs::path dir = fs::temp_directory_path() / "s09_rename";
    fs::create_directory(dir);
    const fs::path official = dir / "checkpoint";
    const fs::path pending = dir / "checkpoint.tmp";
    if (!write_synced(official, "value=4 through=1\n")) {
        return 1;
    }

    // 新内容先写进临时文件。这一步中途断电，正式文件一个字节也没有动过。
    if (!write_synced(pending, "value=6 through=2\n")) {
        return 1;
    }
    std::cout << "before rename: " << read_line(official) << '\n';

    // 改名是一步完成的：改名之前读到完整的旧文件，改名之后读到完整的新文件。
    fs::rename(pending, official);

    // 「这个名字指向哪个文件」记在目录里，所以目录本身也要同步一次。
    const int dir_fd = open(dir.c_str(), O_RDONLY);
    const bool dir_synced = dir_fd >= 0 && fsync(dir_fd) == 0;
    if (dir_fd >= 0) {
        close(dir_fd);
    }
    std::cout << "after rename: " << read_line(official) << '\n';
    std::cout << "tmp_exists=" << fs::exists(pending) << " dir_synced=" << dir_synced << '\n';
    fs::remove_all(dir);
}
