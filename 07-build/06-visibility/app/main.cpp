// 这个程序回答：应用只链接了几何库，它找得到单位库的头文件吗？
#include "geometry/area.h"
#include <iostream>

int main() {
    std::cout << "geometry 找得到 unit/scale.h：" << (geometry_sees_unit() ? "是" : "否") << '\n';
#if __has_include("unit/scale.h")
    std::cout << "app 找得到 unit/scale.h：是\n";
#else
    std::cout << "app 找得到 unit/scale.h：否\n";
#endif
    std::cout << "area(2, 3) = " << area(2, 3) << '\n';
}
