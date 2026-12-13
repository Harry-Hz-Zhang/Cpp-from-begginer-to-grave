#include <iostream>

struct Checkpoint {
    int value;
    int through; // 这份数据已经包含了哪一条日志的修改？
};

int main() {
    Checkpoint saved{4, 1};

    // 第 2 条日志把值改为 6。假设这次保存同时记下了数据和进度。
    int current = 6;
    saved = {current, 2};
    std::cout << "page=" << saved.value << " through=" << saved.through << '\n';
}
