#include <iostream>

int main() {
    int start{2};
    int rows{3};
    int width{3};
    int position = start + rows * width;    // 先算 3 行一共占几个位置，再加起点。
    int other = (start + rows) * width;     // 先把起点和行数相加，这次连起点也乘了 3。
    std::cout << position << ' ' << other << '\n';
}
