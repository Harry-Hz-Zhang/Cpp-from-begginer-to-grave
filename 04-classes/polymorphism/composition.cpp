#include <iostream>
#include <memory>
#include <utility>

struct Scan {
    void execute() const { std::cout << "scan "; }
};

class Filter {
public:
    explicit Filter(std::unique_ptr<Scan> input) : input_(std::move(input)) {}

    void execute() const {
        input_->execute();  // 先让输入端读取数据。
        std::cout << "filter\n";
    }

private:
    std::unique_ptr<Scan> input_;  // Filter 持有一个 Scan。
};

int main() {
    Filter filter{std::make_unique<Scan>()};
    filter.execute();
}
