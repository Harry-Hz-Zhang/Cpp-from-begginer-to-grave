#include "engine.h"

#include <bit>
#include <queue>
#include <utility>

namespace step5 {
namespace {

constexpr char kind_upsert = 1;
constexpr char kind_erase = 2;

}  // namespace

using step4::get;
using step4::put;

Engine::Engine(const std::filesystem::path& log_path, std::size_t capacity)
    : keys_(capacity), labels_(capacity), vectors_(capacity * dim), deleted_(capacity / 64 + 1),
      log_(log_path, [this](const std::string& payload) { apply(payload); }) {}

bool Engine::upsert(int key, int label, const Point& point) {
    std::lock_guard lock(write_mutex_);  // 从校验到发布，整个过程只有一个写者。
    if (written_ == labels_.size()) {
        return false;  // 第一步，校验：表已经写满。校验不过就不写日志。
    }
    std::string payload{kind_upsert};
    put(payload, static_cast<std::uint32_t>(key), 4);
    put(payload, static_cast<std::uint32_t>(label), 4);
    for (float value : point) {
        put(payload, std::bit_cast<std::uint32_t>(value), 4);
    }
    log_.append(payload);  // 第二步和第三步：追加日志，同步到存储设备。
    apply(payload);        // 第四步写各列，第五步发布。两步都在 apply 里。
    return true;
}

bool Engine::erase(int key) {
    std::lock_guard lock(write_mutex_);
    if (!key_to_row_.contains(key)) {
        return false;
    }
    std::string payload{kind_erase};
    put(payload, static_cast<std::uint32_t>(key), 4);
    log_.append(payload);
    apply(payload);
    return true;
}

void Engine::apply(const std::string& payload) {
    const int key = static_cast<int>(get(payload, 1, 4));
    const auto old = key_to_row_.find(key);
    if (payload[0] == kind_upsert) {
        // 先把新行的每一列写完整。此刻读线程看到的已发布行数还是旧的，不会来读这一行。
        const std::size_t row = written_;
        keys_[row] = key;
        labels_[row] = static_cast<int>(get(payload, 5, 4));
        for (std::size_t i = 0; i < dim; ++i) {
            vectors_[row * dim + i] = std::bit_cast<float>(static_cast<std::uint32_t>(get(payload, 9 + i * 4, 4)));
        }
        ++written_;
        // 再发布。release 保证：读线程用 acquire 读到这个新行数时，上面写进各列的数据它一定看得到。
        published_.store(written_, std::memory_order_release);
    }
    if (old != key_to_row_.end()) {
        // 最后才给旧行打删除标记。fetch_or 只把这一位改成 1，不影响同一个整数里的其他位。
        deleted_[old->second / 64].fetch_or(std::uint64_t{1} << (old->second % 64), std::memory_order_release);
        key_to_row_.erase(old);
    }
    if (payload[0] == kind_upsert) {
        key_to_row_[key] = written_ - 1;
    }
}

std::vector<Hit> Engine::nearest(const Point& query, int upper_bound, std::size_t k) const {
    // 查询一开始就把已发布行数读出来，之后整次查询只看这么多行。写线程此后追加的行与这次查询无关。
    const std::size_t count = published_.load(std::memory_order_acquire);

    using Candidate = std::pair<float, std::size_t>;
    std::priority_queue<Candidate> best;
    for (std::size_t row = 0; row < count; ++row) {
        const bool deleted = (deleted_[row / 64].load(std::memory_order_acquire) >> (row % 64)) & 1U;
        if (deleted || labels_[row] >= upper_bound) {
            continue;
        }
        float sum = 0;
        for (std::size_t i = 0; i < dim; ++i) {
            const float diff = vectors_[row * dim + i] - query[i];
            sum += diff * diff;
        }
        best.emplace(sum, row);
        if (best.size() > k) {
            best.pop();
        }
    }
    std::vector<Hit> hits(best.size());
    for (std::size_t i = hits.size(); i-- > 0;) {
        hits[i] = Hit{labels_[best.top().second], best.top().first};
        best.pop();
    }
    return hits;
}

}  // namespace step5
