# 两个小工程各自在自己的目录里声明目标。
add_subdirectory(01-pair)
add_subdirectory(02-library)

# 模块练习默认关闭：苹果自带的编译器不能扫描模块依赖，要换用 Homebrew 的 LLVM。
option(LEARN_MODULES "Build the C++20 named module example" OFF)
if(LEARN_MODULES)
    add_subdirectory(03-module)
endif()

# 开关和生成头文件的练习也可以单独配置。
add_subdirectory(04-options)

# 下面这些实验目录都自带 project()，既能跟着总工程一起构建，也能单独配置。
add_subdirectory(06-visibility)     # 三个目标排成一条链，观察 PRIVATE、PUBLIC、INTERFACE。
add_subdirectory(07-symbols)        # 函数体写进头文件时，inline 起什么作用。
add_subdirectory(08-library-kinds)  # 静态库、动态库、对象库和接口库的对照。
add_subdirectory(09-phases)         # 配置、生成、构建、运行四个时刻。
add_subdirectory(10-directory)      # 目录级命令和目标级命令的作用范围。
add_subdirectory(12-build-types)    # 构建类型和三种检查器。

# 这三份脚本由 CMake 直接解释，不需要 C++ 编译器。
add_test(NAME s07_words COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/words.cmake")
set_tests_properties(s07_words PROPERTIES PASS_REGULAR_EXPRESSION "收到 1 个参数\n-- 收到 2 个参数")
add_test(NAME s07_files COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/list.cmake")
set_tests_properties(s07_files PROPERTIES PASS_REGULAR_EXPRESSION "还剩 2 个文件\n-- 编译 main.cpp\n-- 编译 distance.cpp")
add_test(NAME s07_scope COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/scope.cmake")
set_tests_properties(s07_scope PROPERTIES PASS_REGULAR_EXPRESSION "总共 4 行，选出 2 行")

# 下面三个目录是完全独立的小工程，不并入总工程的目标。
# 每项测试都另开一个构建目录，把它当作最外层工程，依次配置、构建，再运行它自己的测试。
# 这样每次跑测试都在证明：这份样板离开课程总工程也能用。
function(s07_standalone_test name directory)
    add_test(NAME ${name} COMMAND "${CMAKE_CTEST_COMMAND}"
        --build-and-test "${CMAKE_CURRENT_SOURCE_DIR}/${directory}" "${CMAKE_CURRENT_BINARY_DIR}/standalone/${directory}"
        --build-generator "${CMAKE_GENERATOR}"
        --build-options ${ARGN}
        --test-command "${CMAKE_CTEST_COMMAND}" --output-on-failure)
    set_tests_properties(${name} PROPERTIES TIMEOUT 180)
endfunction()

# 05-from-scratch：从空目录搭起来的多目录工程样板，含静态库、应用和测试。
s07_standalone_test(s07_from_scratch 05-from-scratch "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}")
# 11-glob：用通配符收集源文件。并入总工程会让每次构建都先复查一遍目录，所以单独放。
s07_standalone_test(s07_glob 11-glob "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}")
# 13-toolchain：工具链文件只对最外层工程起作用，所以只能单独配置。
s07_standalone_test(s07_toolchain 13-toolchain
    "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/13-toolchain/my-toolchain.cmake")
