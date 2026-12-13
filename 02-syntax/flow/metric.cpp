#include <iostream>

// 这里给两种向量计算方式各取一个名字，避免让读者猜数字 0 和 1 代表什么。
enum class Metric { SquaredDistance, InnerProduct };

int main() {
    Metric selected{Metric::SquaredDistance};
    switch (selected) {
        case Metric::SquaredDistance:
            std::cout << "squared distance\n";
            break;  // 离开 switch，避免继续执行下一段。
        case Metric::InnerProduct:
            std::cout << "inner product\n";
            break;
    }
}
