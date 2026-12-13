#include <iostream>
#include <sstream>
#include <string>

int main() {
    // 这段文本模拟文件里的两行记录，空格隔开编号和分数。
    std::istringstream input{"4 3\n6 5\n"};
    std::string line;
    std::getline(input, line);
    std::getline(input, line); // 第二次读取从下一行开始。

    // 把一行文字中的两组数字读成整数。
    std::istringstream row{line};
    int id = 0, score = 0;
    row >> id >> score;
    std::cout << "row=" << id << " score=" << score << '\n';
}
