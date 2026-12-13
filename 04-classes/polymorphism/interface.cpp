#include <iostream>

struct Score {
    virtual float compute(float x) const = 0;  // 纯虚函数要求具体实现给出算法。
    virtual ~Score() = default;
};

struct Square final : public Score {
    float compute(float x) const override { return x * x; }
};

struct Double final : public Score {
    float compute(float x) const override { return x + x; }
};

// 这里接收基类引用，运行时根据传进来的对象决定调用哪个 compute。
float evaluate(const Score& method) {
    return method.compute(3);
}

int main() {
    Square square;
    Double twice;
    std::cout << evaluate(square) << ' ' << evaluate(twice) << '\n';
}
