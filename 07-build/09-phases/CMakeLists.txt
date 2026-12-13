# 这份清单给配置、生成、构建、运行四个时刻各安排了一句带标签的话。
cmake_minimum_required(VERSION 3.28)
project(PhasesLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# 配置时刻：CMake 读到这两行就立刻执行。
message(STATUS "[配置] CMake 正在逐行读这份清单")
execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "[配置] execute_process 在读到这一行时立刻运行")

add_executable(s07_phases hello.cpp)

# 配置时刻还不知道最终文件在哪里，所以这一行只会原样打印尖括号。
message(STATUS "[配置] 此刻打印生成器表达式：$<TARGET_FILE:s07_phases>")

# 生成时刻：清单全部读完以后，CMake 才把尖括号换成真实路径，写进 where.txt。
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/where.txt" CONTENT "$<TARGET_FILE:s07_phases>\n")

# 构建时刻：这条命令只是被写进规则，由 Ninja 在链接出程序之后执行。
add_custom_command(TARGET s07_phases POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E echo "[构建] 刚刚链接出 $<TARGET_FILE_NAME:s07_phases>"
    VERBATIM)

# 运行时刻：CTest 启动程序，核对它自己打印的那句话。
add_test(NAME s07_phases COMMAND s07_phases)
set_tests_properties(s07_phases PROPERTIES PASS_REGULAR_EXPRESSION "^\\[运行\\] hello\n$")
