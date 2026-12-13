#include <iostream>

// struct 把属于同一个结果的两项数据放在一起。末尾有分号。
struct Hit {
    int row;
    float distance;
};

Hit search() {
    // 用成员名给各项赋初值时，书写顺序要与声明顺序相同。
    return Hit{.row = 7, .distance = 4};
}

int main() {
    Hit result = search();
    std::cout << "row=" << result.row << " distance=" << result.distance << '\n';
}
