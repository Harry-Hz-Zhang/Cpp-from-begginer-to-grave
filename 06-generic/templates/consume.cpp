#include <iostream>
#include <utility>
#include <vector>

struct Result {
    std::vector<int> ids;

    std::vector<int> take() && {
        return std::move(ids); // 把成员持有的数组转交给调用者。
    }
};

int main() {
    Result result{{7, 9}};
    auto ids = std::move(result).take();
    std::cout << ids.front() << '\n';
}
