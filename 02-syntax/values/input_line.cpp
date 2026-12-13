// 这个示例回答：读一个词和读一整行有什么区别？
#include <iostream>
#include <string>

int main() {
    std::string word;
    std::string rest;
    std::cin >> word;              // >> 遇到空格就停，只读到第一个词。
    std::getline(std::cin, rest);  // getline 一直读到行尾，把这一行剩下的内容全部拿走。
    std::cout << '[' << word << "] [" << rest << "]\n";
}
