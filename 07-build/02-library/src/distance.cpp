#include "lesson/distance.h"

int lesson::squared_distance(int a, int b) {
    // 在一条数轴上，两点的距离平方等于坐标差的平方。
    int delta = a - b;
    return delta * delta;
}
