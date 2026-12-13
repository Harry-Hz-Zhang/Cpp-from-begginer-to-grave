# 这个目录既能并入课程总工程，也能单独当作一个工程打开，所以自己写了前两行。
cmake_minimum_required(VERSION 4.4)
project(OptionsLab LANGUAGES CXX)
# 单独打开这个目录时，也可以从这里启动 CTest。
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# 配置时先写出头文件，改开关后再看文件内容。
# option 定义一个布尔开关，配置时用 -DLESSON_VERBOSE=ON 打开，它的值记在缓存里。
option(LESSON_VERBOSE "Print the calculation before the answer" OFF)
set(POINTS 3)
# 把模板里的 @变量@ 换成当前的值，写到构建目录里的 settings.h。
configure_file(settings.h.in settings.h @ONLY)

add_executable(s07_options main.cpp)
# 生成的头文件在构建目录里，所以把构建目录加入这个目标的头文件搜索路径。
target_include_directories(s07_options PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
# 相当于在编译命令上加 -DFACTOR=2，源码里可以直接使用 FACTOR。
target_compile_definitions(s07_options PRIVATE FACTOR=2)
# 目标名仍是 s07_options，生成的程序文件名改成 score。
set_target_properties(s07_options PROPERTIES OUTPUT_NAME score)

# 开关不同，程序的输出不同，所以期望的输出也跟着开关走。
add_test(NAME s07_options COMMAND s07_options)
if(LESSON_VERBOSE)
    set_tests_properties(s07_options PROPERTIES PASS_REGULAR_EXPRESSION "^3 x 2 = 6\n$")
else()
    set_tests_properties(s07_options PROPERTIES PASS_REGULAR_EXPRESSION "^6\n$")
endif()

# 只有请求 s07_copy 时，构建工具才会按需复制这份模板。
add_custom_command(
    OUTPUT copy.txt
    COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_CURRENT_SOURCE_DIR}/settings.h.in" copy.txt
    DEPENDS settings.h.in
    VERBATIM)
add_custom_target(s07_copy DEPENDS copy.txt)
