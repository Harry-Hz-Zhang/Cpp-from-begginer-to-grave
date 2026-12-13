#include <iostream>
#include <queue>

int main() {
    std::queue<int> tasks;
    tasks.push(9);
    tasks.push(2);
    while (!tasks.empty()) {
        // 先读队首，再把它移出队列。
        int id = tasks.front();
        tasks.pop();
        std::cout << "task=" << id << " left=" << tasks.size() << '\n';
    }
}
