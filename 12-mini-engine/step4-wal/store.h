// 第 4 步：在第 3 步的表外面包一层。每次修改先记日志并同步，再改内存里的表；启动时重放日志。
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "../step3-delete/table.h"
#include "log.h"

namespace step4 {

using step3::Hit;
using step3::Point;

class Store {
public:
    // 打开时把日志里的记录重放一遍，表就回到了上次关闭（或者崩溃）之前的样子。
    explicit Store(const std::filesystem::path& log_path);

    void upsert(int key, int label, const Point& point);
    bool erase(int key);
    std::vector<Hit> nearest(const Point& query, int upper_bound, std::size_t k) const {
        return table_.nearest(query, upper_bound, k);
    }

    std::size_t live() const { return table_.live(); }
    const Log& log() const { return log_; }

private:
    void apply(const std::string& payload);  // 把一条日志记录的内容应用到表上。在线写入和重放都走它。

    step3::Table table_;  // 写在 log_ 前面：log_ 的构造函数在重放时就要用到 table_。
    Log log_;
};

}  // namespace step4
