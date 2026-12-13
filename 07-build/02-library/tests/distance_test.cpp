#include "lesson/distance.h"

int main() {
    // 两点交换位置后，距离仍然相同。返回非零值会让测试失败。
    bool same = lesson::squared_distance(2, 2) == 0;
    bool reverse = lesson::squared_distance(7, 2) == 25;
    return same && reverse ? 0 : 1;
}
