// 故意出错的示例：读取数组最后一个元素后面的位置。只用来观察地址检查器的报告。
#include <iostream>

int main() {
    int* values = new int[3]{1, 2, 3};
    int index = 3;                    // 合法下标只有 0、1、2。
    std::cout << values[index] << '\n';
    delete[] values;
}
