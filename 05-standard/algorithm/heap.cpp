#include <iostream>
#include <queue>

int main() {
    std::priority_queue<int> distances;
    for (int d : {4, 9, 1}) distances.push(d);
    std::cout << distances.top() << ' ';  // 距离最大的记录最先出局。
    distances.pop();
    std::cout << distances.top() << '\n';
}
