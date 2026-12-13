// 这个示例回答：缓冲池装满以后还要装新的一块，应该把哪一块换出去？
#include <iostream>
#include <list>

struct Frame {
    int block;  // 这个位置装着文件里的第几块数据。
    int users;  // 有几个查询正借用着它。大于 0 时不能换出。
};

// 列表最前面是最近刚用过的块，最后面是最久没用的块。池里最多同时放两块。
std::list<Frame> pool;
constexpr std::size_t capacity = 2;

// 借用一块数据。池里没有时要「从文件装载」，装不下就先换出一块。
void pin(int block) {
    for (auto it = pool.begin(); it != pool.end(); ++it) {
        if (it->block == block) {
            ++it->users;
            pool.splice(pool.begin(), pool, it);  // 刚被使用，挪到最前面。
            return;
        }
    }
    if (pool.size() == capacity) {
        // 从最久没用的一头往前找，第一块没人借用的就是要换出的。
        for (auto it = pool.rbegin(); it != pool.rend(); ++it) {
            if (it->users == 0) {
                std::cout << "evict " << it->block << " to load " << block << '\n';
                pool.erase(std::next(it).base());
                break;
            }
        }
    }
    pool.push_front({block, 1});
}

void unpin(int block) {
    for (Frame& frame : pool) {
        if (frame.block == block) {
            --frame.users;
        }
    }
}

int main() {
    pin(1);
    pin(2);
    unpin(2);  // 第 2 块用完了。第 1 块还被借着。
    pin(3);    // 第 1 块更久没用，但它还在使用中，所以换出的是第 2 块。
    unpin(1);
    unpin(3);
    pin(4);    // 现在两块都没人用，换出更久没用的第 1 块。
    std::cout << "pool:";
    for (const Frame& frame : pool) {
        std::cout << ' ' << frame.block;
    }
    std::cout << '\n';
}
