// 只有头文件的库：全部实现都写在头文件里，没有任何 .cpp。
#pragma once
#include <string>

// 函数体放在头文件里，所以要写 inline。
inline std::string polite(const std::string& name) {
    return "hello, " + name;
}
