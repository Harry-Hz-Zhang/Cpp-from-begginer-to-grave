// 这个示例回答：怎样查询一个类型的对齐要求，又怎样要求编译器按更大的倍数对齐？
#include <cstdint>
#include <iostream>

struct Plain {
    float values[4];
};

// alignas(64) 要求每个 Wide 对象的起始地址都是 64 的倍数。
struct alignas(64) Wide {
    float values[4];
};

int main() {
    Wide wide{};
    auto address = reinterpret_cast<std::uintptr_t>(&wide);   // 把地址当作整数来做取余。
    std::cout << alignof(Plain) << ' ' << sizeof(Plain) << ' '
              << alignof(Wide) << ' ' << sizeof(Wide) << ' '
              << (address % 64 == 0) << '\n';
}
