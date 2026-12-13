// 这个示例回答：怎样让优先队列先交出最小的数，而不是最大的数？
#include <functional>
#include <iostream>
#include <queue>
#include <vector>

struct Hit {
    int id;
    int distance;
};

int main() {
    // 三个模板实参依次是：元素类型、底层容器、比较器。std::greater 让最小的数排在堆顶。
    std::priority_queue<int, std::vector<int>, std::greater<int>> nearest;
    for (int d : {4, 9, 1}) nearest.push(d);
    std::cout << nearest.top() << ' ';

    // 元素是结构体时，用 lambda 说明谁应该排在后面，再用 decltype 取出这个 lambda 的类型。
    auto farther = [](const Hit& a, const Hit& b) { return a.distance > b.distance; };
    std::priority_queue<Hit, std::vector<Hit>, decltype(farther)> candidates;
    candidates.push({7, 4});
    candidates.push({2, 1});
    std::cout << candidates.top().id << '\n';
}
