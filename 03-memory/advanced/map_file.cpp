// 这个示例回答：不把文件内容读进自己的数组，能不能直接把文件当成一段内存来读？
#include <iostream>
#include <string_view>

#include <stdlib.h>     // mkstemp
#include <sys/mman.h>   // mmap 和 munmap
#include <unistd.h>     // write、close、unlink

int main() {
    char path[] = "/tmp/s03_map_XXXXXX";
    int fd = mkstemp(path);   // 创建并打开一个临时文件，fd 是操作系统给它的编号。
    write(fd, "rows", 4);

    // 请操作系统把文件的前 4 个字节映射成一段只读内存，返回这段内存的起始地址。
    void* start = mmap(nullptr, 4, PROT_READ, MAP_PRIVATE, fd, 0);
    std::string_view text(static_cast<const char*>(start), 4);   // 视图只借用这段内存。
    std::cout << text << '\n';

    munmap(start, 4);   // 映射也是资源，用完要解除。
    close(fd);
    unlink(path);       // 删除临时文件。
}
