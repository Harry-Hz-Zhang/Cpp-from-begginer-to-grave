#include <iostream>

// 这一行在时刻 8 创建，在时刻 12 删除。
bool visible(int read_time) {
    constexpr int created = 8;
    constexpr int deleted = 12;
    return created <= read_time && read_time < deleted;
}

int main() {
    // 查询按各自的读取时刻判断可见性。1 表示可见，0 表示不可见。
    std::cout << "at10=" << visible(10) << " at12=" << visible(12) << '\n';
}
