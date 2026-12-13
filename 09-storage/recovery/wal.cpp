#include <iostream>
#include <vector>

int main() {
    int saved_page = 4;
    std::vector<int> saved_log;

    // 用容器模拟已经持久化的日志。此处记录的是修改后的完整值。
    int new_value = 6;
    saved_log.push_back(new_value);

    // 假设日志已经同步成功，数据页还没来得及写回。
    std::cout << "log=" << saved_log.back() << " page=" << saved_page << '\n';
}
