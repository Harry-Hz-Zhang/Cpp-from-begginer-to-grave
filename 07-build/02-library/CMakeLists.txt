# 库没有 main，应用和测试各有一个 main。
# STATIC 表示做成静态库，构建后得到 libs07_math.a。
add_library(s07_math STATIC src/distance.cpp)
# PUBLIC：库自己编译时要用 include 目录，链接这个库的目标也会得到它。
target_include_directories(s07_math PUBLIC include)
# 声明使用这个库至少需要 C++20。
target_compile_features(s07_math PUBLIC cxx_std_20)

# 应用只链接库，不重复列出 distance.cpp，也不用自己写头文件路径。
# PRIVATE：没有别的目标会再链接一个可执行文件，所以不需要往下传。
add_executable(s07_app app/main.cpp)
target_link_libraries(s07_app PRIVATE s07_math)

# 测试程序和应用共用同一份库，被测的代码只编译一次。
add_executable(s07_check tests/distance_test.cpp)
target_link_libraries(s07_check PRIVATE s07_math)
add_test(NAME s07_app COMMAND s07_app)
set_tests_properties(s07_app PROPERTIES PASS_REGULAR_EXPRESSION "^25 *\n$")
# 没有设置正则表达式的测试，只看程序的退出码：返回 0 算通过。
add_test(NAME s07_check COMMAND s07_check)
