// 这个示例回答：中间隔了一层函数以后，本来可以移动的对象为什么被拷贝了？
#include <iostream>
#include <utility>

struct Page {
    Page() = default;
    Page(const Page&) { std::cout << "copy "; }
    Page(Page&&) noexcept { std::cout << "move "; }
};

// 形参 source 有名字，所以在函数体里它是左值，这里总是选中拷贝构造。
template<class T>
Page make_plain(T&& source) { return Page(source); }

// std::forward 把「调用方传进来的是左值还是右值」原样还原出来。
template<class T>
Page make_forward(T&& source) { return Page(std::forward<T>(source)); }

int main() {
    Page kept;
    make_plain(Page{});      // 调用方给的是临时对象，却被拷贝了。
    make_forward(Page{});    // 临时对象被移动。
    make_forward(kept);      // 调用方还要继续用 kept，所以仍然是拷贝。
    std::cout << '\n';
}
