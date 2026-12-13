// 第 5 步的测试：一个写线程不停地追加，两个读线程不停地查询，读线程每次都必须得到 6 和 4。
#include "engine.h"

#include <atomic>
#include <iomanip>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;

int main() {
    const fs::path path = fs::temp_directory_path() / "s12_step5_test.log";
    fs::remove(path);
    step5::Engine engine(path, 256);
    engine.upsert(1, 2, {0.1F, 0.2F, 0.3F, -0.2F});
    engine.upsert(2, 4, {0.2F, 0.1F, 0.3F, 0.4F});
    engine.upsert(3, 6, {0.3F, 0.2F, 0.1F, 0.4F});
    engine.upsert(4, 8, {0.4F, 0.3F, 0.2F, 0.1F});

    const step5::Point query{0.3F, 0.3F, 0.2F, 0.2F};
    std::atomic<bool> done{false};
    std::atomic<int> broken{0};

    // 写线程追加 200 行。这些行的标签小于 7，会通过过滤，但坐标离查询点很远，不应当挤进前两名。
    std::thread writer([&] {
        for (int i = 0; i < 200; ++i) {
            engine.upsert(100 + i, 5, {9.0F, 9.0F, 9.0F, 9.0F});
        }
        done.store(true);
    });
    auto read = [&] {
        std::size_t last = 0;
        while (!done.load()) {
            const std::size_t now = engine.published();
            const auto hits = engine.nearest(query, 7, 2);
            // 已发布行数只增不减；不管写线程写到哪里，前两名始终是标签 6 和 4。
            if (now < last || hits.size() != 2 || hits[0].label != 6 || hits[1].label != 4) {
                broken.fetch_add(1);
            }
            last = now;
        }
    };
    std::thread reader_a(read);
    std::thread reader_b(read);
    writer.join();
    reader_a.join();
    reader_b.join();

    std::cout << std::fixed << std::setprecision(2) << "published=" << engine.published() << " broken=" << broken.load() << '\n';
    for (const auto& hit : engine.nearest(query, 7, 2)) {
        std::cout << "c1=" << hit.label << " distance_squared=" << hit.distance_squared << '\n';
    }
    fs::remove(path);
}
