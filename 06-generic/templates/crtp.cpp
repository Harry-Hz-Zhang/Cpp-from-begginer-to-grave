// 这个示例回答：class Config : public Singleton<Config> 这种「把自己传给基类」的写法在做什么？
#include <iostream>

// 基类是模板，模板参数 T 就是将来继承它的那个类。
template<class T>
class Singleton {
public:
    static T& instance() {
        static T object;   // 局部静态变量只创建一次，每个 T 各有自己的一份。
        return object;
    }
};

// 派生类把自己的名字填进基类的尖括号，于是得到一个返回 Config& 的 instance()。
class Config : public Singleton<Config> {
public:
    int rows{3};
};

class Cache : public Singleton<Cache> {
public:
    int pages{8};
};

int main() {
    Config::instance().rows = 5;
    std::cout << Config::instance().rows << ' ' << Cache::instance().pages << ' '
              << (&Config::instance() == &Config::instance()) << '\n';
}
