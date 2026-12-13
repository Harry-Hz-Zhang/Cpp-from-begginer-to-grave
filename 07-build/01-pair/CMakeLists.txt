# 两个源文件各自编译，最后链接成一个可执行文件。
# add_executable 声明一个可执行文件目标：第一个词是目标名，后面是它的全部源文件。
# 头文件 square.h 不用写在这里，它是被 #include 带进来的。
add_executable(s07_pair main.cpp square.cpp)
# 向 CTest 登记一项测试：运行这个程序，并要求它的输出匹配下面的正则表达式。
add_test(NAME s07_pair COMMAND s07_pair)
set_tests_properties(s07_pair PROPERTIES PASS_REGULAR_EXPRESSION "^25 *\n$")
