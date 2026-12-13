# 把 CLion 创建的小工程接入总工程。
add_subdirectory(first_run)
add_test(NAME first_run COMMAND first_run)
# ^ 和 $ 要求整段输出都匹配。[+] 表示加号本身。
set_tests_properties(first_run PROPERTIES PASS_REGULAR_EXPRESSION
    "^Hello and welcome to C[+][+]!\ni = 1\ni = 2\ni = 3\ni = 4\ni = 5\n$")

# three.cpp 自带 main，因此为它单独创建一个程序。
add_executable(three three.cpp)
add_test(NAME three COMMAND three)
set_tests_properties(three PROPERTIES PASS_REGULAR_EXPRESSION "^3\n$")

# 同一个程序启动两次，第二次传给它两个参数。
add_executable(s01_args args.cpp)
add_test(NAME s01_args COMMAND s01_args)
set_tests_properties(s01_args PROPERTIES PASS_REGULAR_EXPRESSION "^words=0\n$")
add_test(NAME s01_words COMMAND s01_args red "blue sky")
set_tests_properties(s01_words PROPERTIES PASS_REGULAR_EXPRESSION "^words=2\n1=red\n2=blue sky\n$")
