// 第 4 步的日志：一个只追加的文件。每条记录是 16 字节记录头加内容，格式与第 9 章的 record.cpp 相同。
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>

namespace step4 {

class Log {
public:
    // 打开日志。先把文件里已有的完整记录按顺序逐条交给 replay，再截掉不完整的尾部，之后才允许追加。
    Log(const std::filesystem::path& path, const std::function<void(const std::string&)>& replay);
    ~Log();
    Log(const Log&) = delete;             // 日志对象独占这个打开的文件，不允许复制。
    Log& operator=(const Log&) = delete;

    // 追加一条记录并同步到存储设备。这个函数返回时，这条记录断电也不会丢。
    void append(const std::string& payload);

    std::uint64_t last_number() const { return last_number_; }  // 最后一条完整记录的序号。
    std::size_t replayed() const { return replayed_; }          // 打开时重放了几条记录。
    std::size_t dropped() const { return dropped_; }            // 打开时丢弃了多少字节的残缺尾部。

private:
    std::FILE* file_ = nullptr;
    std::uint64_t last_number_ = 0;
    std::size_t replayed_ = 0;
    std::size_t dropped_ = 0;
};

// 把整数按小端序追加到字符串末尾，以及从字符串的某个位置读回来。存表的那一层也用它们编码内容。
void put(std::string& out, std::uint64_t value, int size);
std::uint64_t get(const std::string& data, std::size_t pos, int size);

}  // namespace step4
