// 第 3 步：给每行一个主键，用位图标记被删除的行，更新写成「追加新行，再给旧行打删除标记」。
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace step3 {

constexpr std::size_t dim = 4;
using Point = std::array<float, dim>;

struct Hit {
    int label;
    float distance_squared;
};

class Table {
public:
    // 主键已经存在时不写入，返回 false。
    bool insert(int key, int label, const Point& point);
    // 主键不存在就写入；已经存在就写一行新的，再把旧行标成已删除。
    void upsert(int key, int label, const Point& point);
    // 主键不存在时返回 false。
    bool erase(int key);

    std::vector<Hit> nearest(const Point& query, int upper_bound, std::size_t k) const;

    bool contains(int key) const { return key_to_row_.contains(key); }
    std::size_t rows() const { return labels_.size(); }       // 写入过多少行，包括已删除的。
    std::size_t live() const { return key_to_row_.size(); }  // 现在还有效的行数。

private:
    std::size_t append(int key, int label, const Point& point);
    void mark_deleted(std::size_t row) { deleted_[row / 64] |= std::uint64_t{1} << (row % 64); }
    bool is_deleted(std::size_t row) const { return (deleted_[row / 64] >> (row % 64)) & 1U; }

    std::vector<int> keys_;       // 主键列。
    std::vector<int> labels_;     // 标签列。
    std::vector<float> vectors_;  // 向量列。
    // 删除位图：每行占 1 位，64 行共用一个整数。行只追加不搬动，所以删除只是把这一位改成 1。
    std::vector<std::uint64_t> deleted_;
    // 主键到「最新那一行」行号的映射。被删除的主键不在里面。
    std::unordered_map<int, std::size_t> key_to_row_;
};

}  // namespace step3
