// 这个示例回答：怎样只用一个 vector，始终留住最近的两个距离？
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    std::vector<int> heap;   // 堆顶 heap.front() 是当前留下的数里最大（最差）的一个。
    const std::size_t keep = 2;
    for (int d : {4, 9, 1, 3}) {
        if (heap.size() < keep) {
            heap.push_back(d);
            std::push_heap(heap.begin(), heap.end());   // 把刚放到末尾的数调整到合适的位置。
        } else if (d < heap.front()) {
            std::pop_heap(heap.begin(), heap.end());    // 把堆顶换到末尾。
            heap.back() = d;                            // 用新来的数顶替它。
            std::push_heap(heap.begin(), heap.end());
        }
    }
    std::sort_heap(heap.begin(), heap.end());           // 把堆整理成从小到大。
    std::cout << heap[0] << ' ' << heap[1] << '\n';
}
