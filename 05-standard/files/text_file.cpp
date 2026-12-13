// 这个示例回答：怎样把两行文字写进文件，再读回来？
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    // 在系统的临时目录里拼出一个文件路径，避免弄脏项目目录。
    const auto path = std::filesystem::temp_directory_path() / "s05_text_file.txt";
    {
        std::ofstream out(path);          // 打开文件用于写入。文件不存在就新建，存在就清空。
        out << "rows 3\n" << "name cat\n";
    }                                     // out 在这里销毁，文件随之关闭。

    std::ifstream in(path);               // 打开同一个文件用于读取。
    if (!in) {                            // 打开失败时，流对象当作条件使用会得到假。
        std::cout << "cannot open\n";
        return 1;
    }
    std::string key;
    int rows{};
    in >> key >> rows;                    // 用法和 std::cin 完全一样。
    std::string line;
    std::getline(in, line);               // 读走第一行末尾剩下的换行。
    std::getline(in, line);               // 读到完整的第二行。
    std::cout << key << '=' << rows << " [" << line << "]\n";
    in.close();
    std::filesystem::remove(path);        // 清理临时文件。
}
