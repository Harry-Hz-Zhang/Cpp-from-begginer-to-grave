#include <iostream>

// 点击 main 左边的绿色三角，运行 first_run。

int main() {
    // 先打印一句问候。双引号里的内容会原样显示。
    // lang 保存文字的起始地址，输出时可以直接用它。
    constexpr auto lang = "C++";
    std::cout << "Hello and welcome to " << lang << "!\n";

    for (int i = 1; i <= 5; i++) {
        // 在下一行打断点。第一次停下时 i 是 1，第二次是 2。
        std::cout << "i = " << i << std::endl;
    }
    // 循环结束后，把 0 交给操作系统，表示程序正常结束。
    return 0;
}
