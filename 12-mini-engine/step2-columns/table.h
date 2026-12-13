// 第 2 步：把「一行一个结构体」改成「一列一个数组」，取前几名改用容量为 k 的堆。
#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace step2 {

constexpr std::size_t dim = 4;  // 每行向量固定有 4 个坐标。
using Point = std::array<float, dim>;

struct Hit {
    int label;
    float distance_squared;
};

class Table {
public:
    void add(int label, const Point& point);

    // 只考虑标签小于 upper_bound 的行，最多取 k 条，按距离从近到远返回。距离相同时先写入的排在前面。
    std::vector<Hit> nearest(const Point& query, int upper_bound, std::size_t k) const;

    std::size_t rows() const { return labels_.size(); }

private:
    // 行号就是下标：第 i 行的标签是 labels_[i]，它的四个坐标是 vectors_[i * 4] 到 vectors_[i * 4 + 3]。
    std::vector<int> labels_;     // 标签列。过滤时只读这一列。
    std::vector<float> vectors_;  // 向量列。所有行的坐标首尾相接，放在一段连续的内存里。
};

}  // namespace step2
