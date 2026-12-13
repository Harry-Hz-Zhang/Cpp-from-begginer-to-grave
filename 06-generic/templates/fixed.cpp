#include <array>
#include <cstddef>
#include <iostream>

template<std::size_t N>
struct Point {
    std::array<float, N> coordinates;
};

int main() {
    Point<2> a{{3, 4}};
    Point<3> b{{3, 4, 5}};
    std::cout << a.coordinates.size() << ' ' << b.coordinates.size() << '\n';
}
