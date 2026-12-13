# 这个小工程只能单独配置，因为工具链文件只对最外层工程起作用。
cmake_minimum_required(VERSION 3.28)

message(STATUS "[清单] project() 之前，LESSON_FROM_TOOLCHAIN = [${LESSON_FROM_TOOLCHAIN}]")

# CMake 第一次执行 project() 时读取工具链文件，然后才检测编译器。
project(ToolchainLab LANGUAGES CXX)

message(STATUS "[清单] project() 之后，LESSON_FROM_TOOLCHAIN = [${LESSON_FROM_TOOLCHAIN}]")
message(STATUS "[清单] 选中的编译器是 ${CMAKE_CXX_COMPILER}")

enable_testing()
add_executable(s07_where where.cpp)
add_test(NAME s07_where COMMAND s07_where)
set_tests_properties(s07_where PROPERTIES PASS_REGULAR_EXPRESSION "^toolchain ok\n$")
