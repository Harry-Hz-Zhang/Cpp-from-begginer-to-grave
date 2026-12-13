#include "table.h"

#include <queue>
#include <utility>

namespace step3 {

std::size_t Table::append(int key, int label, const Point& point) {
    const std::size_t row = labels_.size();
    keys_.push_back(key);
    labels_.push_back(label);
    vectors_.insert(vectors_.end(), point.begin(), point.end());
    if (row % 64 == 0) {
        deleted_.push_back(0);  // 每满 64 行，位图就要再多一个整数。
    }
    return row;
}

bool Table::insert(int key, int label, const Point& point) {
    if (key_to_row_.contains(key)) {
        return false;
    }
    key_to_row_[key] = append(key, label, point);
    return true;
}

void Table::upsert(int key, int label, const Point& point) {
    const auto old = key_to_row_.find(key);
    const std::size_t row = append(key, label, point);  // 先把新行写好。
    if (old != key_to_row_.end()) {
        mark_deleted(old->second);  // 再给旧行打删除标记。旧行的数据原地不动。
    }
    key_to_row_[key] = row;  // 主键从此指向新行。
}

bool Table::erase(int key) {
    const auto found = key_to_row_.find(key);
    if (found == key_to_row_.end()) {
        return false;
    }
    mark_deleted(found->second);
    key_to_row_.erase(found);
    return true;
}

std::vector<Hit> Table::nearest(const Point& query, int upper_bound, std::size_t k) const {
    using Candidate = std::pair<float, std::size_t>;
    std::priority_queue<Candidate> best;
    for (std::size_t row = 0; row < labels_.size(); ++row) {
        // 和第 2 步相比只多了一个条件：被删除的行直接跳过，不占名额。
        if (is_deleted(row) || labels_[row] >= upper_bound) {
            continue;
        }
        const float* vector = vectors_.data() + row * dim;
        float sum = 0;
        for (std::size_t i = 0; i < dim; ++i) {
            const float diff = vector[i] - query[i];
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

}  // namespace step3
