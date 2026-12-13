// 这个示例回答：怎样把内存里的三个 float 原样写进文件，再原样读回来？
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "s05_binary_file.bin";
    std::vector<float> vector{1.5f, 2.5f, 4.0f};
    {
        std::ofstream out(path, std::ios::binary);   // 二进制模式：写进去的字节不做任何转换。
        // write 需要字节的起点和字节数。reinterpret_cast 把 float 的地址当成字节的地址。
        out.write(reinterpret_cast<const char*>(vector.data()), vector.size() * sizeof(float));
    }
    std::cout << std::filesystem::file_size(path) << ' ';   // 3 个 float，一共 12 个字节。

    std::vector<float> loaded(3);                    // 先准备好能装下 3 个 float 的空间。
    std::ifstream in(path, std::ios::binary);
    in.read(reinterpret_cast<char*>(loaded.data()), loaded.size() * sizeof(float));
    std::cout << in.gcount() << ' ' << loaded[2] << '\n';   // gcount 报告上一次实际读到几个字节。
    in.close();
    std::filesystem::remove(path);
}
