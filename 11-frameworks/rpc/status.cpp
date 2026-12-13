#include <absl/status/statusor.h>
#include <iostream>
#include <string_view>

// 表里只有一个名字。成功时返回编号，查不到时说明原因。
absl::StatusOr<int> lookup(std::string_view name) {
    if (name == "cat") return 7;
    return absl::NotFoundError("no such row");
}

int main() {
    for (auto name : {"cat", "dog"}) {
        auto result = lookup(name);
        if (result.ok()) std::cout << *result << ' ';
        else std::cout << result.status().code() << '\n';
    }
}
