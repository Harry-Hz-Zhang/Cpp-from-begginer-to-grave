#include <iostream>

int main(int argc, char* argv[]) {
    // argv[0] 留给启动程序的名字，用户输入的单词从下标 1 开始。
    std::cout << "words=" << argc - 1 << '\n';
    for (int i = 1; i < argc; ++i) {
        std::cout << i << '=' << argv[i] << '\n';
    }
}
