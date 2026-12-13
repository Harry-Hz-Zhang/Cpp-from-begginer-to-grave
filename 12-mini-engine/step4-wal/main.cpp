// 第 4 步的演示：写入四行以后「关掉程序」，再打开时数据还在；日志尾部多出半条记录也能认出来。
#include "store.h"

#include <fstream>
#include <iomanip>
#include <iostream>

namespace fs = std::filesystem;

void show(const step4::Store& store) {
    std::cout << "replayed=" << store.log().replayed() << " dropped=" << store.log().dropped() << " live=" << store.live() << '\n';
    for (const auto& hit : store.nearest({0.3F, 0.3F, 0.2F, 0.2F}, 7, 2)) {
        std::cout << "c1=" << hit.label << " distance_squared=" << hit.distance_squared << '\n';
    }
}

int main() {
    std::cout << std::fixed << std::setprecision(2);
    const fs::path path = fs::temp_directory_path() / "s12_step4_demo.log";
    fs::remove(path);  // 上一次运行如果被强行中断，可能留下旧文件，先清掉。
    {
        // 第一次运行：四次写入，每一次都先落盘再改内存。离开花括号相当于程序退出，内存里的表消失了。
        step4::Store store(path);
        store.upsert(1, 2, {0.1F, 0.2F, 0.3F, -0.2F});
        store.upsert(2, 4, {0.2F, 0.1F, 0.3F, 0.4F});
        store.upsert(3, 6, {0.3F, 0.2F, 0.1F, 0.4F});
        store.upsert(4, 8, {0.4F, 0.3F, 0.2F, 0.1F});
    }
    std::cout << "log bytes=" << fs::file_size(path) << '\n';
    {
        step4::Store store(path);  // 第二次运行：表是空的，靠重放日志把四行找回来。
        show(store);
    }
    // 模拟第五次写入写到一半就断电：日志末尾多出 10 个字节，连一个记录头都不够。
    std::ofstream(path, std::ios::binary | std::ios::app) << std::string(10, '\x19');
    {
        step4::Store store(path);  // 第三次运行：前四条照常重放，残缺的尾部被丢弃。
        show(store);
    }
    fs::remove(path);
}
