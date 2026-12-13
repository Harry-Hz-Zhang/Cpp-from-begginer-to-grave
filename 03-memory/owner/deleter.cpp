// 这个示例回答：独占指针能不能管理 new 以外的资源，例如一个打开的文件？
#include <cstdio>
#include <iostream>
#include <memory>

// 自定义删除器：独占指针销毁时不执行 delete，而是调用这个函数。
void close_file(std::FILE* file) {
    std::cout << "closing ";
    std::fclose(file);
}

int main() {
    {
        // 尖括号里的第二项是删除器的类型，圆括号里的第二项是删除器本身。
        std::unique_ptr<std::FILE, void (*)(std::FILE*)> file(std::tmpfile(), close_file);
        std::fputs("row", file.get());   // get() 借出裸指针给 C 函数使用。
        std::cout << "written ";
    }   // file 离开作用域，close_file 被自动调用。
    std::cout << "done\n";
}
