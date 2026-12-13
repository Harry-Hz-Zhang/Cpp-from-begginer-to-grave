#include <cstdio>
#include <iostream>

int main() {
    // 系统创建一个临时文件供本次运行读写，关闭文件时会自动删除它。
    std::FILE* file = std::tmpfile();
    if (!file) {
        std::perror("tmpfile");
        return 1;
    }

    // 两条记录各占两个字节，每条记录先放编号，再放分数。
    const unsigned char records[]{4, 3, 6, 5};
    // fwrite 返回实际写出的单元数。它和要写的数量不相等，就说明写入失败了。
    if (std::fwrite(records, 1, sizeof(records), file) != sizeof(records)) {
        std::perror("fwrite");
        return 1;
    }

    // 从文件开头跳过第一条记录，下一次读取就能拿到第二条记录的编号。
    // fseek 成功时返回 0。fgetc 读不到字节时返回 EOF，它不是文件里的数据。
    if (std::fseek(file, 2, SEEK_SET) != 0) {
        std::perror("fseek");
        return 1;
    }
    const int id = std::fgetc(file);
    std::fclose(file);
    if (id == EOF) {
        std::cout << "read failed: no byte at this offset\n";
        return 1;
    }
    std::cout << "second=" << id << '\n';
}
