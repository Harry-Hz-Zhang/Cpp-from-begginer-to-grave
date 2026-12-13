#include "store.h"

#include <bit>
#include <cstdint>

namespace step4 {
namespace {

constexpr char kind_upsert = 1;
constexpr char kind_erase = 2;

}  // namespace

Store::Store(const std::filesystem::path& log_path)
    : log_(log_path, [this](const std::string& payload) { apply(payload); }) {}

void Store::upsert(int key, int label, const Point& point) {
    // 内容的布局：1 字节操作类型、4 字节主键、4 字节标签、4 个 4 字节的小数，一共 25 字节。
    std::string payload{kind_upsert};
    put(payload, static_cast<std::uint32_t>(key), 4);
    put(payload, static_cast<std::uint32_t>(label), 4);
    for (float value : point) {
        put(payload, std::bit_cast<std::uint32_t>(value), 4);  // 把小数的 4 个字节原样当成整数来存。
    }
    log_.append(payload);  // 第一步：记日志并同步。这一步失败会抛出异常，内存里的表不会被改动。
    apply(payload);        // 第二步：日志已经落盘，再改内存。
}

bool Store::erase(int key) {
    if (!table_.contains(key)) {
        return false;  // 先校验。不会生效的操作不写日志。
    }
    std::string payload{kind_erase};
    put(payload, static_cast<std::uint32_t>(key), 4);
    log_.append(payload);
    apply(payload);
    return true;
}

void Store::apply(const std::string& payload) {
    const int key = static_cast<int>(get(payload, 1, 4));
    if (payload[0] == kind_erase) {
        table_.erase(key);
        return;
    }
    Point point;
    for (std::size_t i = 0; i < point.size(); ++i) {
        point[i] = std::bit_cast<float>(static_cast<std::uint32_t>(get(payload, 9 + i * 4, 4)));
    }
    table_.upsert(key, static_cast<int>(get(payload, 5, 4)), point);
}

}  // namespace step4
