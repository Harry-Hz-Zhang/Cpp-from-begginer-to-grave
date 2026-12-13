// 这个示例回答：函数有好几个提前返回的出口时，怎样保证每个出口都会关闭文件？
#include <cstdio>
#include <iostream>

// 构造时打开文件，析构时关闭文件。让对象在析构时自动归还资源的写法，英文缩写是 RAII。
class File {
public:
    File() : file_(std::tmpfile()) { std::cout << "open "; }
    ~File() {
        std::fclose(file_);
        std::cout << "close ";
    }
    File(const File&) = delete;              // 一个文件只能关一次，所以禁止复制。
    File& operator=(const File&) = delete;
    std::FILE* get() const { return file_; }

private:
    std::FILE* file_;
};

int save(int rows) {
    File file;
    if (rows < 0) return -1;   // 出口一：没有写任何 fclose。
    if (rows == 0) return 0;   // 出口二。
    std::fputs("row", file.get());
    return rows;               // 出口三。三个出口都会经过 file 的析构函数。
}

int main() {
    int a = save(-1);
    std::cout << a << ' ';
    int b = save(0);
    std::cout << b << ' ';
    int c = save(2);
    std::cout << c << '\n';
}
