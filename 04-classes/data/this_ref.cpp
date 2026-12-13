#include <iostream>

class Count {
public:
    Count& add(int n) {
        rows_ += n;
        return *this;    // this 是当前对象的地址，*this 就是当前对象。
    }

    int rows() const { return rows_; }

private:
    int rows_{};
};

int main() {
    Count count;
    Count& result = count.add(2).add(3);
    std::cout << count.rows() << ' ' << (&result == &count) << '\n';
}
