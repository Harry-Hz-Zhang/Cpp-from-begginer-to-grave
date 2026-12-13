// 这个示例回答：把一个整数和两个小数原样写进磁盘文件以后，文件里到底是哪些字节？
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <iostream>

int main() {
    // 只在系统的临时目录里写文件，程序结束前会把它删掉。
    const auto path = std::filesystem::temp_directory_path() / "s09_raw_file.bin";
    const std::uint32_t id = 300;
    const float values[]{1.5F, -2.0F};

    // "wb" 表示新建文件并按二进制方式写。fwrite 返回实际写出的单元数，必须核对。
    std::FILE* out = std::fopen(path.c_str(), "wb");
    if (!out || std::fwrite(&id, sizeof(id), 1, out) != 1 || std::fwrite(values, sizeof(float), 2, out) != 2) {
        std::perror("write");
        return 1;
    }
    std::fclose(out);  // 关闭文件时，还留在程序缓冲里的字节会被交给操作系统。

    // 重新打开文件，一个字节一个字节地读出来，用十六进制打印。
    std::FILE* in = std::fopen(path.c_str(), "rb");
    if (!in) {
        std::perror("read");
        return 1;
    }
    std::cout << "bytes:";
    for (int byte = std::fgetc(in); byte != EOF; byte = std::fgetc(in)) {
        std::printf(" %02x", static_cast<unsigned>(byte));
    }
    std::cout << '\n';

    // 回到文件开头，再按写入时的类型和顺序读回来。
    std::uint32_t id_back = 0;
    float values_back[2]{};
    std::rewind(in);
    if (std::fread(&id_back, sizeof(id_back), 1, in) != 1 || std::fread(values_back, sizeof(float), 2, in) != 2) {
        std::perror("read");
        return 1;
    }
    std::fclose(in);
    std::filesystem::remove(path);
    std::cout << "id=" << id_back << " values=" << values_back[0] << ' ' << values_back[1] << '\n';
}
