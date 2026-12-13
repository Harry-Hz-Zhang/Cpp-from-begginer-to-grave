# CMake 通过文件集发现模块接口，再根据 import 关系安排编译顺序。
add_library(s07_geometry STATIC)
target_sources(s07_geometry
    # 公开的文件集：使用这个库的目标可以导入里面的模块。
    PUBLIC FILE_SET CXX_MODULES FILES geometry.cppm point.cppm
    # 私有的文件集：s07_internal 是自己起的名字，TYPE 说明里面放的也是模块文件。
    # 这里的分区只给库自己的源文件导入，不向使用者公开。
    PRIVATE FILE_SET s07_internal TYPE CXX_MODULES FILES detail.cppm
    # 普通的实现文件，不需要放进文件集。
    PRIVATE geometry.cpp)
target_compile_features(s07_geometry PUBLIC cxx_std_20)

add_executable(s07_import main.cpp)
target_link_libraries(s07_import PRIVATE s07_geometry)
add_test(NAME s07_import COMMAND s07_import)
set_tests_properties(s07_import PROPERTIES PASS_REGULAR_EXPRESSION "^25 *\n$")
