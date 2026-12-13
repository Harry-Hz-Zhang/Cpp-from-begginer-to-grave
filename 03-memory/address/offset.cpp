#include <iostream>

int main() {
    float row[]{2, 4, 6};
    const float* first = row;  // 在这里，数组名转换成指向首元素的指针。
    // 加一表示前进一个 float 的位置。两种写法都取得第二个数。
    std::cout << *(first + 1) << ' ' << first[1] << '\n';
    std::cout << "bytes per float=" << sizeof(float) << '\n';
}
