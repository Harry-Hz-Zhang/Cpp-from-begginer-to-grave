#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    // 这行里最大的绝对值是 12.7，把它对应到整数 127。
    const std::vector<float> row{12.7F, -2.34F};
    float peak = 0;
    for (float x : row) {
        peak = std::max(peak, std::abs(x));
    }
    const float step = peak / 127;

    // 先算出第二个数占多少格，再四舍五入。还原后只能得到约 -2.3。
    const auto code = static_cast<std::int8_t>(std::round(row[1] / step));
    std::cout << "整数编码是 " << static_cast<int>(code) << "，还原值是 " << code * step << '\n';
    return code == -23 ? 0 : 1;
}
