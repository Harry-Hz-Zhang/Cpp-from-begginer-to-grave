#include <cmath>
#include <iostream>
#include <vector>

// 这两个向量的长度都大于零。把每个坐标除以长度，方向保持不变。
void normalize(std::vector<float>& point) {
    const float length = std::sqrt(point[0] * point[0] + point[1] * point[1]);
    for (float& coordinate : point) {
        coordinate /= length;
    }
}

int main() {
    std::vector<float> query{3, 0};
    std::vector<float> row{4, 3};
    normalize(query);  // 现在是 (1, 0)。
    normalize(row);    // 现在是 (0.8, 0.6)。

    // 两个单位向量的内积就是夹角的余弦值。
    const float score = query[0] * row[0] + query[1] * row[1];
    std::cout << "余弦相似度是 " << score << '\n';
    return std::abs(score - 0.8F) < 0.00001F ? 0 : 1;
}
