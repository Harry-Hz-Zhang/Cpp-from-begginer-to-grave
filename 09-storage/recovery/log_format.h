// 本目录后几个示例共用的日志格式：每条记录是 16 字节的记录头，后面跟着内容。
// 记录头依次是 4 字节内容长度、8 字节日志序号、4 字节校验和，整数都按小端序存放。
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace wal {

constexpr std::size_t header_size = 16;

inline void put(std::string& out, std::uint64_t value, int size) {
    for (int i = 0; i < size; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xff));
    }
}

// 从 data 的 pos 位置起读出 size 个字节，按小端序拼回一个整数。
inline std::uint64_t get(const std::string& data, std::size_t pos, int size) {
    std::uint64_t value = 0;
    for (int i = 0; i < size; ++i) {
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(data[pos + static_cast<std::size_t>(i)])) << (8 * i);
    }
    return value;
}

inline std::uint32_t checksum(const std::string& payload) {
    std::uint32_t sum = 0;
    for (char byte : payload) {
        sum = sum * 31 + static_cast<unsigned char>(byte);
    }
    return sum;
}

// 先在内存里把整条记录编好，调用者再一次写出，避免只写出记录头。
inline std::string encode(std::uint64_t number, const std::string& payload) {
    std::string record;
    put(record, payload.size(), 4);
    put(record, number, 8);
    put(record, checksum(payload), 4);
    return record + payload;
}

struct Scan {
    std::uint64_t last_number = 0;  // 最后一条完整记录的日志序号。
    std::string last_payload;       // 最后一条完整记录的内容。
    std::size_t valid_end = 0;      // 最后一条完整记录结束的位置，后面的字节都要丢弃。
    const char* stopped = "end";    // 停止读取的原因。
};

// 从头读到第一条不完整或者校验不过的记录为止。
inline Scan scan(const std::string& data) {
    Scan result;
    std::size_t pos = 0;
    while (pos < data.size()) {
        if (data.size() - pos < header_size) {
            result.stopped = "short header";  // 剩下的字节连记录头都不够。
            break;
        }
        const std::size_t length = get(data, pos, 4);
        if (data.size() - pos - header_size < length) {
            result.stopped = "short payload";  // 记录头说的内容长度，文件里没有那么多。
            break;
        }
        const std::string payload = data.substr(pos + header_size, length);
        if (get(data, pos + 12, 4) != checksum(payload)) {
            result.stopped = "bad checksum";  // 字节数够，但内容和校验和对不上。
            break;
        }
        result.last_number = get(data, pos + 4, 8);
        result.last_payload = payload;
        pos += header_size + length;
        result.valid_end = pos;
    }
    return result;
}

}  // namespace wal
