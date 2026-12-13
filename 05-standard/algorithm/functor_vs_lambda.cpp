// 这个示例回答：lambda 和手写的函数对象是什么关系？
#include <algorithm>
#include <iostream>
#include <vector>

// 手写版本：一个带 operator() 的小类，成员 limit 记住及格线。
struct AtLeast {
    int limit;
    bool operator()(int n) const { return n >= limit; }
};

int main() {
    std::vector<int> scores{4, 5, 9};
    int limit = 5;
    AtLeast by_hand{limit};                                   // 把 5 复制进对象的成员。
    auto by_lambda = [limit](int n) { return n >= limit; };   // 编译器替你生成一个同样的类。
    limit = 8;                                                // 两个对象里存的都是副本，仍然是 5。
    std::cout << std::count_if(scores.begin(), scores.end(), by_hand) << ' '
              << std::count_if(scores.begin(), scores.end(), by_lambda) << ' '
              << sizeof(by_hand) << sizeof(by_lambda) << '\n';   // 两个对象都只装着一个 int。
}
