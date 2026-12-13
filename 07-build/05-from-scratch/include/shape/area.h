// 这个头文件回答：使用 shape 库的人能调用什么？
#pragma once

namespace shape {
// 这里只有声明。函数体放在 src/area.cpp，整个程序里只有那一份。
int area(int width, int height);
}
