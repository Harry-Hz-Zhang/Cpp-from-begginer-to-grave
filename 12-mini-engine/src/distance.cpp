#include "distance.h"

namespace mini {

float squared_distance(const Point& a, const Point& b) {
    float sum = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const float diff = a[i] - b[i];
        sum += diff * diff;
    }
    return sum;  // 比较远近时，平方和越小的点就越近。
}

}  // namespace mini
