// 这个示例回答：写在成员函数里的 lambda，怎样用到对象自己的成员？
#include <algorithm>
#include <iostream>
#include <vector>

class Filter {
public:
    explicit Filter(int limit) : limit_(limit) {}

    int count(const std::vector<int>& scores) const {
        // [this] 把指向当前对象的指针放进 lambda，里面才能读到成员 limit_。
        auto passed = [this](int n) { return n >= limit_; };
        return static_cast<int>(std::count_if(scores.begin(), scores.end(), passed));
    }

private:
    int limit_;
};

int main() {
    Filter filter{5};
    std::cout << filter.count({4, 5, 9}) << '\n';
}
