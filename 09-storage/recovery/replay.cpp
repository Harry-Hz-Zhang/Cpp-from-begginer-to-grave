#include <iostream>

struct Entry {
    int number;
    int value;
};

int main() {
    // 从上一节的检查点开始。第 1、2 条修改已经保存在数据里。
    int value = 6;
    constexpr int through = 2;
    const Entry log[]{{1, 4}, {2, 6}, {3, 9}};

    int replayed = 0;
    for (const Entry& entry : log) {
        if (entry.number > through) {
            value = entry.value;
            ++replayed;
        }
    }
    std::cout << "replayed=" << replayed << " value=" << value << '\n';
}
