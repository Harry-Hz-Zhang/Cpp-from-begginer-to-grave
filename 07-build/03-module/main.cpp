#include <iostream>
import lesson.geometry;

int main() {
    // 调用者只需要导入主模块，不用单独寻找 point 分区。
    Point p{3, 4};
    std::cout << length_squared(p) << '\n';
}
