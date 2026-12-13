#include "table.h"

#include <algorithm>
#include <queue>
#include <utility>

namespace step2 {

void Table::add(int label, const Point& point) {
    labels_.push_back(label);
    vectors_.insert(vectors_.end(), point.begin(), point.end());  // 把四个坐标接在向量列的末尾。
}

std::vector<Hit> Table::nearest(const Point& query, int upper_bound, std::size_t k) const {
    // 堆里每一项是（距离平方，行号）。队首是其中最差的一项：距离最大，距离相同时行号最大。
    using Candidate = std::pair<float, std::size_t>;
    std::priority_queue<Candidate> best;

    for (std::size_t row = 0; row < labels_.size(); ++row) {
        if (labels_[row] >= upper_bound) {
            continue;  // 过滤只看标签列，不合格的行连向量列都不用碰。
        }
        const float* vector = vectors_.data() + row * dim;  // 这一行的第一个坐标在向量列里的位置。
        float sum = 0;
        for (std::size_t i = 0; i < dim; ++i) {
            const float diff = vector[i] - query[i];
            sum += diff * diff;
        }
        best.emplace(sum, row);
        if (best.size() > k) {
            best.pop();  // 超过 k 项就淘汰最差的，所以堆里始终不超过 k 项。
        }
    }

    // 从堆里取出来的顺序是从差到好，所以倒着填进结果。
    std::vector<Hit> hits(best.size());
    for (std::size_t i = hits.size(); i-- > 0;) {
        hits[i] = Hit{labels_[best.top().second], best.top().first};
        best.pop();
    }
    return hits;
}

}  // namespace step2
