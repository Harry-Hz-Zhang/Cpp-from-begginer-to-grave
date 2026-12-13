# 根清单：只做全局设置，再决定进入哪些子目录。
cmake_minimum_required(VERSION 3.28)          # 必须是根清单的第一条命令。
project(Shape VERSION 0.1.0 LANGUAGES CXX)    # 给工程起名，并请 CMake 找到 C++ 编译器。

# 这三行要写在创建任何目标之前，后面的每个目标都会继承它们。
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 默认关闭。打开以后，配置阶段需要取得 GoogleTest 的源码。
option(SHAPE_WITH_GTEST "Also build the tests written with GoogleTest" OFF)

# enable_testing() 必须写在根清单，并且要在进入 tests 之前。
# 漏掉这一行时 add_test 不会报错，但是 ctest 会说 No tests were found。
enable_testing()

add_subdirectory(src)     # 静态库 shape
add_subdirectory(app)     # 可执行程序 shape_app
add_subdirectory(tests)   # 测试程序
