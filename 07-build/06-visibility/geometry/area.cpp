// 这个文件回答：编译几何库自己时，找得到单位库的头文件吗？
#include "geometry/area.h"

// __has_include 在预处理时回答「这条 #include 现在找得到文件吗」。
#if __has_include("unit/scale.h")
#include "unit/scale.h"
int area(int width, int height) { return width * height * scale(); }
bool geometry_sees_unit() { return true; }
#else
// 找不到头文件时走这条分支，面积不再乘以 10。
int area(int width, int height) { return width * height; }
bool geometry_sees_unit() { return false; }
#endif
