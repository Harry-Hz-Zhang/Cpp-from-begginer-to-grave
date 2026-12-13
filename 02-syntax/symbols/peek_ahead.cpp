// 这个示例回答：后面几章才细讲的 *、&、-> 长什么样？（先认个脸，第 3、4 章会讲）
#include <iostream>
#include <string>

int main() {
    int row{7};
    int* address = &row;    // 声明里的 * 表示指针；表达式里变量前面的 & 表示取地址。
    int& alias = row;       // 声明里的 & 表示引用，alias 是 row 的另一个名字。
    *address = 8;           // 表达式里指针前面的 * 表示「到那个地址去」，这里改的是 row。
    alias = alias * 2;      // 两个数之间的 * 仍然是乘法。row 现在是 16。

    std::string name{"row"};
    std::string* where = &name;
    // 对象用点号访问成员，指针用箭头访问成员。两句问的是同一个字符串的长度。
    std::cout << row << ' ' << name.size() << ' ' << where->size() << '\n';
}
