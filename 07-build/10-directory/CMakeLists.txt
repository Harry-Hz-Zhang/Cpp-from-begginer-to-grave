# 同一个 who.cpp 编成两个程序：一个在目录级命令之前创建，一个在之后创建。
cmake_minimum_required(VERSION 3.28)
project(DirectoryLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

add_executable(s07_dir_before who.cpp)

# 目录级命令：只影响这一行之后、在本目录和它的子目录里创建的目标。
add_compile_options(-DFROM_OPTIONS)

# 全局参数变量：它是一段普通文字，追加时必须把原来的值一起写上。
# CMake 在处理完本目录以后才读取它，所以前后两个目标都会受影响。
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DFROM_FLAGS")

add_executable(s07_dir_after who.cpp)

# 目标级命令：点名只给 s07_dir_after，写在哪里都不会影响别的目标。
target_compile_definitions(s07_dir_after PRIVATE FROM_TARGET)

add_test(NAME s07_dir_before COMMAND s07_dir_before)
set_tests_properties(s07_dir_before PROPERTIES PASS_REGULAR_EXPRESSION
    "^add_compile_options=无 CMAKE_CXX_FLAGS=有 target=无\n$")
add_test(NAME s07_dir_after COMMAND s07_dir_after)
set_tests_properties(s07_dir_after PROPERTIES PASS_REGULAR_EXPRESSION
    "^add_compile_options=有 CMAKE_CXX_FLAGS=有 target=有\n$")
