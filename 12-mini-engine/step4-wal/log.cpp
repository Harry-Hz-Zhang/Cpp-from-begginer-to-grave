#include "log.h"

#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <unistd.h>

namespace step4 {
namespace {

constexpr std::size_t header_size = 16;  // 4 字节内容长度、8 字节序号、4 字节校验和。

std::uint32_t checksum(const std::string& payload) {
    std::uint32_t sum = 0;
    for (char byte : payload) {
        sum = sum * 31 + static_cast<unsigned char>(byte);
    }
    return sum;
}

}  // namespace

void put(std::string& out, std::uint64_t value, int size) {
    for (int i = 0; i < size; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xff));
    }
}

std::uint64_t get(const std::string& data, std::size_t pos, int size) {
    std::uint64_t value = 0;
    for (int i = 0; i < size; ++i) {
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(data[pos + static_cast<std::size_t>(i)])) << (8 * i);
    }
    return value;
}

Log::Log(const std::filesystem::path& path, const std::function<void(const std::string&)>& replay) {
    std::string data;
    if (std::ifstream in(path, std::ios::binary); in) {
        data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }

    // 从头读到第一条不完整或者校验不过的记录为止。valid_end 是最后一条完整记录结束的位置。
    std::size_t valid_end = 0;
    while (data.size() - valid_end >= header_size) {
        const std::size_t length = get(data, valid_end, 4);
        if (data.size() - valid_end - header_size < length) {
            break;  // 记录头说的内容长度，文件里没有那么多字节。
        }
        const std::string payload = data.substr(valid_end + header_size, length);
        if (get(data, valid_end + 12, 4) != checksum(payload) || get(data, valid_end + 4, 8) != last_number_ + 1) {
            break;  // 内容和校验和对不上，或者序号不连续。
        }
        replay(payload);
        ++last_number_;
        ++replayed_;
        valid_end += header_size + length;
    }
    dropped_ = data.size() - valid_end;
    if (dropped_ > 0) {
        std::filesystem::resize_file(path, valid_end);  // 截掉残缺的尾部，新记录才能接在完整记录后面。
    }

    file_ = std::fopen(path.c_str(), "ab");  // "ab" 表示按二进制追加：每次写入都接在文件末尾。
    if (!file_) {
        throw std::runtime_error("cannot open log file");
    }
}

Log::~Log() {
    if (file_) {
        std::fclose(file_);
    }
}

void Log::append(const std::string& payload) {
    // 整条记录先在内存里编好，再一次写出。分两次写的话，可能只写出记录头就失败了。
    std::string record;
    put(record, payload.size(), 4);
    put(record, last_number_ + 1, 8);
    put(record, checksum(payload), 4);
    record += payload;

    bool ok = std::fwrite(record.data(), 1, record.size(), file_) == record.size();  // 进入程序自己的缓冲区。
    ok = ok && std::fflush(file_) == 0;                                              // 交给操作系统。
#ifdef F_FULLFSYNC
    ok = ok && fcntl(fileno(file_), F_FULLFSYNC) == 0;  // 让操作系统把它写到存储设备上（macOS）。
#else
    ok = ok && fsync(fileno(file_)) == 0;               // 其他系统用 fsync。
#endif
    if (!ok) {
        throw std::runtime_error("cannot persist log record");
    }
    ++last_number_;  // 同步成功以后，这条记录才算数。
}

}  // namespace step4
