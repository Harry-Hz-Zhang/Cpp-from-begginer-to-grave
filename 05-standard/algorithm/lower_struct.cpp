// 这个示例回答：一组结构体按 id 排好了序，怎样用二分查找定位某个 id？
#include <algorithm>
#include <iostream>
#include <vector>

struct Posting {
    int id;
    float weight;
};

int main() {
    std::vector<Posting> postings{{2, 0.5f}, {4, 1.5f}, {8, 0.25f}};
    // 第四个实参是比较函数：左边是容器里的元素，右边是要找的目标，只拿 id 来比。
    auto pos = std::lower_bound(postings.begin(), postings.end(), 4,
                                [](const Posting& p, int id) { return p.id < id; });
    // 迭代器指向结构体时，用箭头访问它的成员。
    std::cout << pos->id << ' ' << pos->weight << ' ' << (pos - postings.begin()) << '\n';
}
