# 观察两件事：构建类型带来哪些编译参数，三种检查器怎样打开。
cmake_minimum_required(VERSION 3.28)
project(BuildTypesLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# 第一件事：同一个 mode.cpp，在不同的 CMAKE_BUILD_TYPE 下打印不同的结果。
add_executable(s07_mode mode.cpp)
add_test(NAME s07_mode COMMAND s07_mode)
set_tests_properties(s07_mode PROPERTIES PASS_REGULAR_EXPRESSION "^NDEBUG=(有|无) 优化=(开|关)\n$")

# 第二件事：检查器。取值可以是 address、undefined 或 thread，默认留空表示不开。
set(S07_SANITIZE "" CACHE STRING "Sanitizer for the three broken examples: address, undefined or thread")

# 下面三个程序都故意带着错误，所以只登记可执行文件，不登记成测试。
find_package(Threads REQUIRED)
add_executable(s07_over over.cpp)
add_executable(s07_wrap wrap.cpp)
add_executable(s07_race race.cpp)
target_link_libraries(s07_race PRIVATE Threads::Threads)

foreach(broken s07_over s07_wrap s07_race)
    if(S07_SANITIZE)
        # 编译时要插入检查代码，链接时要接上检查器的运行库，所以两条命令成对出现。
        target_compile_options(${broken} PRIVATE -fsanitize=${S07_SANITIZE} -fno-omit-frame-pointer -g)
        target_link_options(${broken} PRIVATE -fsanitize=${S07_SANITIZE})
    endif()
endforeach()
