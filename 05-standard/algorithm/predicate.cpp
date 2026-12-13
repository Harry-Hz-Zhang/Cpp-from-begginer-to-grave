#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::vector<int> scores{4, 5, 9};
    int limit = 5;
    auto keep = [limit](int n) { return n >= limit; };
    limit = 8;
    // begin() 指向第一个元素，end() 是最后一个元素的后面。
    std::cout << std::count_if(scores.begin(), scores.end(), keep) << '\n';
}
