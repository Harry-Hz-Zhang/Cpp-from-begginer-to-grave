#include <arm_neon.h>
#include <iostream>

int main() {
    // 这个实验只在支持 NEON 的 64 位 Arm 处理器上编译。
    const float a[]{1, 2, 3, 4, 5};
    const float b[]{0, 1, 1, 1, 1};
    float scalar = 0;
    for (int i = 0; i < 5; ++i) {
        scalar += a[i] * b[i];
    }

    // 两次加载分别取出两组数的前四项。一次乘法同时得到 0、2、3、4。
    const float32x4_t products = vmulq_f32(vld1q_f32(a), vld1q_f32(b));
    // 把四个乘积加起来，再单独补上第五项。
    const float grouped = vaddvq_f32(products) + a[4] * b[4];
    std::cout << "逐项算得 " << scalar << "，分组算得 " << grouped << '\n';
    return scalar == 14 && grouped == scalar ? 0 : 1;
}
