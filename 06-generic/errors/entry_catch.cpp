// 这个示例回答：错误发生在三层调用的最里面，为什么只在最外面写一次 try？
#include <iostream>
#include <stdexcept>

void check(int row) {
    if (row < 0) throw std::runtime_error("negative row");   // 最里层：发现错误，抛出。
}

void insert(int row) {
    check(row);                                  // 中间层：什么都不用写，异常会自己穿过去。
    std::cout << "insert " << row << ", ";
}

// 入口：一次请求从这里开始。所有的错误都在这里统一处理。
bool run(int row) {
    std::cout << "begin, ";
    try {
        insert(row);
        std::cout << "commit\n";
        return true;
    } catch (const std::exception& error) {
        std::cout << "rollback (" << error.what() << ")\n";
    } catch (...) {                              // 三个点接住任何类型的异常，放在最后兜底。
        std::cout << "rollback (unknown)\n";
    }
    return false;
}

int main() {
    run(7);
    run(-1);
}
