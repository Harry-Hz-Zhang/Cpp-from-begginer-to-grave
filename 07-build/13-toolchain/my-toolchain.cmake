# 一份最小的工具链文件。真实的工具链文件在这里指定编译器、目标平台和查找路径。
message(STATUS "[工具链] 正在读取 my-toolchain.cmake")

# 在工具链文件里选编译器。CMake 检测编译器之前就会读到这一行。
set(CMAKE_CXX_COMPILER "/usr/bin/clang++")

# 一个自己起名的变量，用来观察它什么时候变得可见。
set(LESSON_FROM_TOOLCHAIN "来自工具链文件")
