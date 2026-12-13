#include <algorithm>
#include <iostream>
#include <vector>

struct Hit {
    int id;
    int distance;
};

int main() {
    std::vector<Hit> hits{{7, 1}, {1, 4}, {2, 1}};
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {
        if (a.distance == b.distance) return a.id < b.id;
        return a.distance < b.distance;
    });
    for (const Hit& hit : hits) std::cout << hit.id << ' ';
    std::cout << '\n';
}
