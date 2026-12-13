#include <iostream>
#include <vector>

struct Operator {
    virtual ~Operator() = default;
    virtual void execute(std::vector<int>& rows) const = 0;
};

struct Filter final : Operator {
    void execute(std::vector<int>& rows) const override {
        // 把不满足 c1 < 7 的记录从这一批结果里移走。
        std::erase_if(rows, [](int label) { return label >= 7; });
    }
};

int main() {
    std::vector<int> batch{2, 4, 6, 8};
    Filter filter;
    const Operator& step = filter;
    step.execute(batch);
    for (int value : batch) std::cout << value << ' ';
    std::cout << '\n';
}
