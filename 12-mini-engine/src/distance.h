#pragma once

#include "mini/table.h"

namespace mini {

// 这是库内部使用的函数，应用程序只需要包含公开的表头文件。
float squared_distance(const Point& a, const Point& b);

}  // namespace mini
