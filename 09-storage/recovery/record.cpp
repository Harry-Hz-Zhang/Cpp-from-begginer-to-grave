// 这个示例回答：一条带记录头的日志记录由哪些字节组成，每个字节是什么含义？
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>

// 按小端序把一个整数的低 size 个字节追加到 out 末尾，低位字节排在前面。
void put(std::string& out, std::uint64_t value, int size) {
    for (int i = 0; i < size; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xff));
    }
}

// 校验和由内容算出。读的时候重算一遍，结果对不上就说明内容坏了或者没写完。
std::uint32_t checksum(const std::string& payload) {
    std::uint32_t sum = 0;
    for (char byte : payload) {
        sum = sum * 31 + static_cast<unsigned char>(byte);
    }
    return sum;
}

int main() {
    // 这条记录的意思是「第 2 条修改：把分数改成 6」。内容只有 1 个字节。
    const std::string payload{static_cast<char>(6)};
    std::string record;
    put(record, payload.size(), 4);   // 第 0 至 3 字节：内容有多长。
    put(record, 2, 8);                // 第 4 至 11 字节：日志序号。
    put(record, checksum(payload), 4);  // 第 12 至 15 字节：校验和。
    record += payload;                // 第 16 字节起：内容本身。

    std::cout << "size=" << record.size() << "\nbytes:";
    for (char byte : record) {
        std::printf(" %02x", static_cast<unsigned>(static_cast<unsigned char>(byte)));
    }
    std::cout << '\n';
}
