#include <spdlog/spdlog.h>

int main() {
    // 两个占位符依次填入行号和距离。
    spdlog::info("row={} distance={}", 7, 25);
}
