// 这个示例回答：throw 抛出的异常由哪一个 catch 接住？
#include <iostream>
#include <stdexcept>

int check_dim(int dim) {
    if (dim <= 0) throw std::invalid_argument("dim must be positive");   // 抛出以后，下面的语句不再执行。
    if (dim > 4096) throw std::out_of_range("dim too large");
    return dim;
}

int main() {
    for (int dim : {8, 0, 9999}) {
        try {
            std::cout << check_dim(dim) << ' ';
        } catch (const std::invalid_argument& error) {   // 从上往下找第一个类型对得上的 catch。
            std::cout << "invalid: " << error.what() << " | ";
        } catch (const std::exception& error) {          // 标准库的异常都继承自 std::exception，这里兜住其余的。
            std::cout << "other: " << error.what() << '\n';
        }
    }
}
