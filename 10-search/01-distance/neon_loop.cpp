// 这个示例回答：向量很长时，怎样用一个循环四个四个地累加，剩下不足四个的怎么办？
#include <arm_neon.h>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <vector>

// 逐个相乘再累加。这是最容易读懂的写法，也是用来核对答案的基准。
float dot_scalar(const float* a, const float* b, std::size_t dim) {
    float sum = 0;
    for (std::size_t i = 0; i < dim; ++i) {
        sum += a[i] * b[i];
    }
    return sum;
}

float dot_neon(const float* a, const float* b, std::size_t dim) {
    float32x4_t acc = vdupq_n_f32(0);  // 四个累加格，一开始都是 0。
    std::size_t i = 0;
    for (; i + 4 <= dim; i += 4) {
        // 融合乘加：四个位置上各自算 acc + a * b，一条指令同时完成乘法和加法。
        acc = vfmaq_f32(acc, vld1q_f32(a + i), vld1q_f32(b + i));
    }
    float sum = vaddvq_f32(acc);  // 循环结束后才把四个格子加成一个数。
    for (; i < dim; ++i) {
        sum += a[i] * b[i];  // 不足四个的尾巴仍然逐个处理。
    }
    return sum;
}

int main() {
    // 19 个 0.1 分别乘以 1。19 不能被 4 整除，所以最后三个数由尾巴循环处理。
    const std::vector<float> a(19, 0.1F), b(19, 1.0F);
    const float scalar = dot_scalar(a.data(), b.data(), a.size());
    const float grouped = dot_neon(a.data(), b.data(), a.size());
    std::cout << std::setprecision(9) << "逐个累加 " << scalar << "，四个一组 " << grouped << '\n';
    std::cout << "两个结果" << (scalar == grouped ? "完全相同" : "不完全相同") << "，相差 " << std::abs(scalar - grouped) << '\n';
}
