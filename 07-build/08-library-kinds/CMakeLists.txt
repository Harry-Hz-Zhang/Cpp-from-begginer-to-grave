# 同一份 greet.cpp 做成静态库、动态库和对象库，再加一个只有头文件的接口库。
cmake_minimum_required(VERSION 3.28)
project(LibraryKindsLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# 1. 静态库：把目标文件归档成 .a，链接时把用到的部分复制进程序。
add_library(s07_greet_static STATIC greet.cpp)
target_include_directories(s07_greet_static PUBLIC .)
add_executable(s07_use_static main.cpp)
target_link_libraries(s07_use_static PRIVATE s07_greet_static)

# 2. 动态库：生成 .dylib，程序里只记下库的名字，运行时再去加载。
add_library(s07_greet_shared SHARED greet.cpp)
target_include_directories(s07_greet_shared PUBLIC .)
add_executable(s07_use_shared main.cpp)
target_link_libraries(s07_use_shared PRIVATE s07_greet_shared)

# 3. 对象库：只编译出目标文件，不归档。使用者直接拿这些 .o 去链接。
add_library(s07_greet_objects OBJECT greet.cpp)
target_include_directories(s07_greet_objects PUBLIC .)
add_executable(s07_use_objects main.cpp)
target_link_libraries(s07_use_objects PRIVATE s07_greet_objects)

# 4. 接口库：自己不编译任何文件，只把头文件路径这类要求交给使用者。
add_library(s07_polite INTERFACE)
target_include_directories(s07_polite INTERFACE header)
add_executable(s07_use_header polite_main.cpp)
target_link_libraries(s07_use_header PRIVATE s07_polite)

# 5. 导入目标：不是本工程编出来的，只是一组指向外部文件的属性。
find_package(Threads REQUIRED)
get_target_property(threads_imported Threads::Threads IMPORTED)
get_target_property(static_imported s07_greet_static IMPORTED)
if(PROJECT_IS_TOP_LEVEL)
    message(STATUS "Threads::Threads 是导入目标吗：${threads_imported}")
    message(STATUS "s07_greet_static 是导入目标吗：${static_imported}")
endif()

foreach(name static shared objects)
    add_test(NAME s07_use_${name} COMMAND s07_use_${name})
    set_tests_properties(s07_use_${name} PROPERTIES PASS_REGULAR_EXPRESSION "^hello\n$")
endforeach()
add_test(NAME s07_use_header COMMAND s07_use_header)
set_tests_properties(s07_use_header PROPERTIES PASS_REGULAR_EXPRESSION "^hello, reader\n$")
