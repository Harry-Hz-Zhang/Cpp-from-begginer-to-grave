#include <iostream>
#include <string>
#include <vector>

// 列的用法不变，但不同列可以存不同类型。
template<typename T>
struct Column {
    std::vector<T> values;

    void append(const T& value) {
        values.push_back(value);
    }
};

int main() {
    Column<int> ids;
    Column<std::string> names;
    ids.append(7);
    names.append("cat");
    std::cout << ids.values.front() << ' ' << names.values.front() << '\n';
}
