# 两个源文件都包含 twice.h。头文件里的函数带着 inline，所以能正常链接。
cmake_minimum_required(VERSION 3.28)
project(SymbolsLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

add_executable(s07_twice main.cpp helper.cpp)
add_test(NAME s07_twice COMMAND s07_twice)
set_tests_properties(s07_twice PROPERTIES PASS_REGULAR_EXPRESSION "^6\n$")
