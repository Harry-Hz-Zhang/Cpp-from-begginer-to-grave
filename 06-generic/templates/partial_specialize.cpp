// 这个示例回答：能不能给「一类」类型（例如所有指针）单独写一个版本？
#include <iostream>
#include <vector>

// 通用版本。
template<class T>
struct Kind {
    static const char* name() { return "value"; }
};

// 偏特化：尖括号里还留着一个参数 T，类名后面的 T* 表示「任何类型的指针」。
template<class T>
struct Kind<T*> {
    static const char* name() { return "pointer"; }
};

// 偏特化：匹配「装任何类型的 vector」。
template<class T>
struct Kind<std::vector<T>> {
    static const char* name() { return "vector"; }
};

int main() {
    std::cout << Kind<int>::name() << ' ' << Kind<int*>::name() << ' '
              << Kind<std::vector<float>>::name() << '\n';
}
