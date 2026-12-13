# 清单里没有写任何源文件名，全靠通配符到 src 目录里找。
cmake_minimum_required(VERSION 3.28)
project(GlobLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# GLOB_RECURSE 会连子目录一起找。CONFIGURE_DEPENDS 要求每次构建前复查名单，
# 名单变了就先重新配置。实验时把这个词删掉，再对比新增文件后的表现。
file(GLOB_RECURSE s07_glob_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(LENGTH s07_glob_sources s07_glob_count)
message(STATUS "通配符找到 ${s07_glob_count} 个源文件")

add_executable(s07_glob ${s07_glob_sources})
target_compile_definitions(s07_glob PRIVATE SOURCE_COUNT=${s07_glob_count})

add_test(NAME s07_glob COMMAND s07_glob)
set_tests_properties(s07_glob PROPERTIES PASS_REGULAR_EXPRESSION "^源文件数=2 one\\(\\)=1\n$")
