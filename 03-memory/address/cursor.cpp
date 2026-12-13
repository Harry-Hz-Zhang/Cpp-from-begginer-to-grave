#include <iostream>

// 从左往右读完一个字符后，调用方的指针也要停在下一个字符上。
char read_one(const char*& cursor) {
    char letter = *cursor;
    ++cursor;
    return letter;
}

int main() {
    const char text[]{"AB"};
    const char* next = text;
    char first = read_one(next);
    std::cout << first << ' ' << *next << '\n';
}
