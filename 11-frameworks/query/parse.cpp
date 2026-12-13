#include <iostream>
#include <sstream>
#include <string>

struct LessThan {
    std::string column;
    int limit;
};

int main() {
    // 这个小练习约定输入一定是“列名 < 整数”，三项之间有空格。
    std::istringstream text{"c1 < 7"};
    LessThan condition;
    char symbol;
    text >> condition.column >> symbol >> condition.limit;
    std::cout << condition.column << ' ' << symbol << ' ' << condition.limit << '\n';
}
