// 这个示例回答：往 vector 里追加元素以后，之前记下的地址和视图还指着原来的元素吗？
#include <iostream>
#include <span>
#include <vector>

int main() {
    std::vector<int> ids{7};
    ids.shrink_to_fit();                 // 让容量尽量贴近元素个数，下一次追加就必须扩容。
    const int* old_place = ids.data();   // 记下第一个元素现在的地址。
    std::span<const int> view{ids};      // 视图里记的也是这个地址，外加元素个数 1。

    ids.push_back(8);   // 原来那块内存已满，vector 申请更大的一块，把元素搬过去，再释放旧的。

    std::cout << "moved=" << (old_place != ids.data())
              << " stale=" << (view.data() != ids.data())
              << " size=" << view.size() << '\n';
    // 此后 old_place 和 view 都指着已经释放的旧内存。本例只比较地址，不去读它们。
}
