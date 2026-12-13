// 第 5 步的演示：单线程下的行为与第 4 步相同。四行数据，答案仍然是 6 和 4，重启后数据还在。
#include "engine.h"

#include <iomanip>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    std::cout << std::fixed << std::setprecision(2);
    const fs::path path = fs::temp_directory_path() / "s12_step5_demo.log";
    fs::remove(path);
    {
        step5::Engine engine(path, 16);
        engine.upsert(1, 2, {0.1F, 0.2F, 0.3F, -0.2F});
        engine.upsert(2, 4, {0.2F, 0.1F, 0.3F, 0.4F});
        engine.upsert(3, 6, {0.3F, 0.2F, 0.1F, 0.4F});
        engine.upsert(4, 8, {0.4F, 0.3F, 0.2F, 0.1F});
    }
    step5::Engine engine(path, 16);  // 重新打开，靠重放日志恢复四行。
    std::cout << "published=" << engine.published() << '\n';
    for (const auto& hit : engine.nearest({0.3F, 0.3F, 0.2F, 0.2F}, 7, 2)) {
        std::cout << "c1=" << hit.label << " distance_squared=" << hit.distance_squared << '\n';
    }
    fs::remove(path);
}
