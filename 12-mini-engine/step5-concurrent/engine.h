// 第 5 步：允许一个写线程和多个读线程同时工作。写操作用一把锁排队，读操作不加锁，只看已发布的行。
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "../step4-wal/log.h"

namespace step5 {

constexpr std::size_t dim = 4;
using Point = std::array<float, dim>;

struct Hit {
    int label;
    float distance_squared;
};

class Engine {
public:
    // capacity 是最多能写多少行。各列一次分配到位，以后不再搬动，读线程手里的位置才不会失效。
    Engine(const std::filesystem::path& log_path, std::size_t capacity);

    // 写操作：任何线程都可以调用，内部用写锁保证同一时刻只有一个在执行。表满了返回 false。
    bool upsert(int key, int label, const Point& point);
    bool erase(int key);

    // 读操作：任何线程随时可以调用，不拿锁，也不会被正在进行的写操作挡住。
    std::vector<Hit> nearest(const Point& query, int upper_bound, std::size_t k) const;
    std::size_t published() const { return published_.load(std::memory_order_acquire); }

private:
    void apply(const std::string& payload);  // 调用者必须已经持有写锁，或者正处在启动重放阶段。

    std::mutex write_mutex_;  // 写锁：所有写操作在它下面排队，一个做完下一个才开始。

    // 三列都按 capacity 预先分配。写线程只写下标不小于 published_ 的位置，读线程只读下标小于它的位置。
    std::vector<int> keys_;
    std::vector<int> labels_;
    std::vector<float> vectors_;
    std::vector<std::atomic<std::uint64_t>> deleted_;  // 删除位图。读写线程会同时碰同一个整数，所以用原子类型。

    std::size_t written_ = 0;                          // 已经写进各列的行数。只有持写锁的线程读写它。
    std::unordered_map<int, std::size_t> key_to_row_;  // 主键到最新行号。也只有持写锁的线程读写它。
    std::atomic<std::size_t> published_{0};            // 已发布行数：读线程唯一需要知道的「表有多长」。

    step4::Log log_;  // 写在最后：它的构造函数会重放日志，重放时要用到上面所有成员。
};

}  // namespace step5
