add_executable(shape_app main.cpp)

# 应用只写了这一行，就同时得到了库的头文件路径和库文件。
target_link_libraries(shape_app PRIVATE shape)

add_test(NAME shape_app COMMAND shape_app)
set_tests_properties(shape_app PROPERTIES PASS_REGULAR_EXPRESSION "^12\n$")

# 安装规则：执行 cmake --install 时，把程序复制到安装目录的 bin 子目录。
install(TARGETS shape_app)
