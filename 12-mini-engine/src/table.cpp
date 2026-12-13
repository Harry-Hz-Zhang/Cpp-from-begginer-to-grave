#include "mini/table.h"

#include <algorithm>

#include "distance.h"

namespace mini {

void Table::add(int label, const Point& point) {
    rows_.push_back(Row{label, point});  // 这里会把四个坐标复制到新行里。
}

std::vector<Hit> Table::nearest(const Point& query, int upper_bound, std::size_t k) const {
    std::vector<Hit> hits;
    for (const Row& row : rows_) {
        // 先筛掉不符合条件的行。它们不会占用前 k 个名额。
        if (row.label < upper_bound) {
            const float distance = squared_distance(row.point, query);
            hits.push_back(Hit{row.label, distance});
        }
    }

    // 稳定排序会保留相同距离的行原来的先后顺序。
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {
        return a.distance_squared < b.distance_squared;
    });
    if (hits.size() > k) {
        hits.resize(k);  // 只截短，多要几行也不会凭空补出新行。
    }
    return hits;
}

}  // namespace mini
