#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace mini {

// 一行固定存四个坐标。Point 和 std::array<float, 4> 是同一种类型。
using Point = std::array<float, 4>;

// 查询结果只带回标签和距离的平方。
struct Hit {
    int label;
    float distance_squared;
};

class Table {
public:
    void add(int label, const Point& point);

    // 只考虑标签小于 upper_bound 的行，最多取 k 条。距离相同时按写入顺序返回。
    std::vector<Hit> nearest(const Point& query, int upper_bound, std::size_t k) const;

private:
    struct Row {
        int label;
        Point point;
    };

    std::vector<Row> rows_;  // 表拥有每一行，调用者不需要替它保管坐标。
};

}  // namespace mini
