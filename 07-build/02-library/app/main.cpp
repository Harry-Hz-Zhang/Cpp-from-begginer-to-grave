#include "lesson/distance.h"
#include <iostream>

int main() {
    // main 负责展示结果，计算本身交给库。
    std::cout << lesson::squared_distance(2, 7) << '\n';
}
