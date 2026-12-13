#include <iostream>
#include <optional>
#include <vector>

int main() {
    std::vector<std::optional<int>> grades{0, std::nullopt, 7};
    for (const auto& grade : grades) {
        // 问的是有没有成绩，得了零分仍然算有成绩。
        if (grade.has_value()) {
            std::cout << "score=" << *grade << '\n';
        } else {
            std::cout << "missing\n";
        }
    }
}
