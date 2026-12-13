#include <iostream>

int main() {
    int published = 4;
    {
        // 第一次尝试只修改自己的副本，随后放弃这次修改。
        int draft = published;
        draft += 2;
        std::cout << "draft=" << draft << ' ';
    }
    std::cout << "rolled_back=" << published;

    // 第二次尝试明确提交，之后的读取才会看到 6。
    int draft = published;
    draft += 2;
    published = draft;
    std::cout << " committed=" << published << '\n';
}
