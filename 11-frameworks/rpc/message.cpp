#include "lookup.pb.h"
#include <iostream>
#include <string>

int main() {
    lesson::Request request;
    request.set_id(7);
    for (float x : {1.0f, 2.0f, 4.0f}) request.add_coordinates(x);

    // 先编码成字节，再用另一个对象把它读回来。
    std::string bytes = request.SerializeAsString();
    lesson::Request copy;
    bool decoded = copy.ParseFromString(bytes);
    std::cout << "decoded=" << decoded << " id=" << copy.id()
              << " count=" << copy.coordinates_size() << '\n';
}
