// 第 4 步的测试：更新和删除也要能重放；坏掉的尾部不能影响前面的记录，也不能挡住后面的追加。
#include "store.h"

#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    const fs::path path = fs::temp_directory_path() / "s12_step4_test.log";
    fs::remove(path);
    {
        step4::Store store(path);
        store.upsert(1, 6, {0, 0, 0, 1});
        store.upsert(2, 4, {0, 0, 0, 2});
        store.upsert(1, 6, {0, 0, 0, 3});  // 更新主键 1。
        store.erase(2);                    // 删除主键 2。
        store.erase(99);                   // 主键不存在，不应当写日志。
    }
    bool replayed = false;
    {
        step4::Store store(path);
        const auto hits = store.nearest({0, 0, 0, 0}, 7, 13);
        replayed = store.log().replayed() == 4 && store.live() == 1 && hits.size() == 1 && hits[0].distance_squared == 9;
    }

    // 把最后一条记录（删除主键 2）的最后一个字节改坏。校验和对不上，这条记录和它后面的字节都要丢弃。
    const auto size = fs::file_size(path);
    {
        std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
        file.seekp(static_cast<std::streamoff>(size - 1));
        file.put('\x7f');
    }
    bool damaged = false;
    bool appended = false;
    {
        step4::Store store(path);  // 删除没有重放，所以主键 2 又回来了。
        damaged = store.log().replayed() == 3 && store.log().dropped() == 21 && store.live() == 2;
        store.upsert(3, 2, {0, 0, 0, 0});  // 截短之后接着追加，序号应当接着 3 往下排。
        appended = store.log().last_number() == 4;
    }
    bool reopened = false;
    {
        step4::Store store(path);
        reopened = store.log().replayed() == 4 && store.log().dropped() == 0 && store.live() == 3;
    }
    fs::remove(path);
    std::cout << "replayed=" << replayed << " damaged=" << damaged << " appended=" << appended << " reopened=" << reopened << '\n';
}
