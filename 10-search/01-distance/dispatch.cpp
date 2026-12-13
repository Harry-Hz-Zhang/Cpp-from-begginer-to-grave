// 这个示例回答：同一个距离函数有两种实现，怎样在程序启动时选好一种，之后都用它？
#include <cstddef>
#include <iostream>
#include <string_view>

#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

// 距离函数的指针类型：接收两个数组和维度，返回一个小数。两种实现的参数和返回值必须完全一样。
using DistanceFn = float (*)(const float* a, const float* b, std::size_t dim);

float l2_scalar(const float* a, const float* b, std::size_t dim) {
    float sum = 0;
    for (std::size_t i = 0; i < dim; ++i) {
        const float diff = a[i] - b[i];
        sum += diff * diff;
    }
    return sum;
}

#if defined(__ARM_NEON)
float l2_neon(const float* a, const float* b, std::size_t dim) {
    float32x4_t acc = vdupq_n_f32(0);
    std::size_t i = 0;
    for (; i + 4 <= dim; i += 4) {
        const float32x4_t diff = vsubq_f32(vld1q_f32(a + i), vld1q_f32(b + i));
        acc = vfmaq_f32(acc, diff, diff);  // 四个差值各自平方，再加进四个累加格。
    }
    float sum = vaddvq_f32(acc);
    for (; i < dim; ++i) {
        const float diff = a[i] - b[i];
        sum += diff * diff;
    }
    return sum;
}
#endif

// 按名字挑一种实现，返回它的地址。不认识的名字，或者这台机器没有 NEON，都退回最普通的写法。
DistanceFn choose(std::string_view kernel) {
#if defined(__ARM_NEON)
    if (kernel == "neon") {
        return &l2_neon;
    }
#endif
    (void)kernel;
    return &l2_scalar;
}

int main() {
    const float a[]{1, 2, 3, 4, 5};
    const float b[]{0, 0, 0, 0, 0};
    for (std::string_view kernel : {"scalar", "neon"}) {
        const DistanceFn distance = choose(kernel);  // 只在这里选一次。
        std::cout << kernel << " 算得 " << distance(a, b, 5) << '\n';  // 之后的调用都经过这个指针。
    }
}
