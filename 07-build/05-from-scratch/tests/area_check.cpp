// 这个测试回答：不用任何框架，怎样告诉 CTest 结果对不对？
#include "shape/area.h"

int main() {
    bool rectangle = shape::area(3, 4) == 12;
    bool zero_width = shape::area(0, 4) == 0;
    // main 返回 0 表示通过，返回其他数字表示失败。
    return rectangle && zero_width ? 0 : 1;
}
