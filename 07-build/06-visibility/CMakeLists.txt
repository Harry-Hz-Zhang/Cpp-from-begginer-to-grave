# 三个目标排成一条链：s07_chain 使用 s07_area，s07_area 使用 s07_unit。
cmake_minimum_required(VERSION 3.28)
project(VisibilityLab LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# 整个实验只换这一个词。配置时用 -DS07_VIS=PUBLIC 或 -DS07_VIS=INTERFACE 切换。
set(S07_VIS PRIVATE CACHE STRING "s07_area links s07_unit with PRIVATE, PUBLIC or INTERFACE")

# 最底层：单位库，只有一个返回 10 的函数。
add_library(s07_unit STATIC unit/scale.cpp)
target_include_directories(s07_unit PUBLIC unit/include)

# 中间层：几何库。它链接单位库时用的词由 S07_VIS 决定。
add_library(s07_area STATIC geometry/area.cpp)
target_include_directories(s07_area PUBLIC geometry/include)
target_link_libraries(s07_area ${S07_VIS} s07_unit)

# 最上层：应用只写了几何库，没有提单位库。
add_executable(s07_chain app/main.cpp)
target_link_libraries(s07_chain PRIVATE s07_area)

add_test(NAME s07_chain COMMAND s07_chain)
if(S07_VIS STREQUAL "PRIVATE")
    set_tests_properties(s07_chain PROPERTIES PASS_REGULAR_EXPRESSION
        "^geometry 找得到 unit/scale.h：是\napp 找得到 unit/scale.h：否\narea\\(2, 3\\) = 60\n$")
endif()

# 单独配置这个目录时，打印 CMake 在几何库身上记下的四个属性。
if(PROJECT_IS_TOP_LEVEL)
    foreach(prop INCLUDE_DIRECTORIES INTERFACE_INCLUDE_DIRECTORIES LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(value s07_area ${prop})
        message(STATUS "s07_area 的 ${prop} = ${value}")
    endforeach()
endif()
