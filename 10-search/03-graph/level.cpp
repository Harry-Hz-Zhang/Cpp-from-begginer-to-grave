// 这个示例回答：分层图里每个点出现在几层，是怎样随机决定的？
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <random>
#include <vector>

int main() {
    constexpr int m = 4;  // 每个点最多保留几个邻居。它同时决定了上层有多稀。
    const double scale = 1.0 / std::log(m);
    std::mt19937 random(42);  // 固定种子，每次运行抽到的层数都一样，方便核对。

    std::vector<int> count(8, 0);
    for (int id = 0; id < 1000; ++id) {
        // 先得到一个大于 0、不超过 1 的随机小数 u。
        const double u = (static_cast<double>(random()) + 1.0) / 4294967296.0;
        // u 越接近 0，负对数越大，层数越高。绝大多数 u 落不到那么小，所以高层的点很少。
        const int level = static_cast<int>(-std::log(u) * scale);
        ++count[static_cast<std::size_t>(std::min(level, 7))];
    }
    for (std::size_t level = 0; level < count.size(); ++level) {
        if (count[level] == 0) {
            continue;
        }
        std::cout << "最高层是第 " << level << " 层的点有 " << count[level] << " 个\n";
    }
}
