add_executable(s04_hit data/hit.cpp)
add_test(NAME s04_hit COMMAND s04_hit)
set_tests_properties(s04_hit PROPERTIES PASS_REGULAR_EXPRESSION "^row=7 distance=4\n$")

add_executable(s04_member_pointer data/member_pointer.cpp)
add_test(NAME s04_member_pointer COMMAND s04_member_pointer)
set_tests_properties(s04_member_pointer PROPERTIES PASS_REGULAR_EXPRESSION "^7 8 8\n$")

add_executable(s04_layout data/layout.cpp)
add_test(NAME s04_layout COMMAND s04_layout)
set_tests_properties(s04_layout PROPERTIES PASS_REGULAR_EXPRESSION "^offset=[1-9][0-9]* alignment=[1-9][0-9]* bytes=[1-9][0-9]*\n$")

add_executable(s04_union_value data/union_value.cpp)
add_test(NAME s04_union_value COMMAND s04_union_value)
set_tests_properties(s04_union_value PROPERTIES PASS_REGULAR_EXPRESSION "^7 1[.]5\n$")

add_executable(s04_constructor data/constructor.cpp)
add_test(NAME s04_constructor COMMAND s04_constructor)
set_tests_properties(s04_constructor PROPERTIES PASS_REGULAR_EXPRESSION "^3 5\n$")

add_executable(s04_default_constructor data/default_constructor.cpp)
add_test(NAME s04_default_constructor COMMAND s04_default_constructor)
set_tests_properties(s04_default_constructor PROPERTIES PASS_REGULAR_EXPRESSION "^10 3\n$")

add_executable(s04_delegate data/delegate.cpp)
add_test(NAME s04_delegate COMMAND s04_delegate)
set_tests_properties(s04_delegate PROPERTIES PASS_REGULAR_EXPRESSION "^0 5\n$")

add_executable(s04_method data/method.cpp)
add_test(NAME s04_method COMMAND s04_method)
set_tests_properties(s04_method PROPERTIES PASS_REGULAR_EXPRESSION "^2 1\n$")

add_executable(s04_this_ref data/this_ref.cpp)
add_test(NAME s04_this_ref COMMAND s04_this_ref)
set_tests_properties(s04_this_ref PROPERTIES PASS_REGULAR_EXPRESSION "^5 1\n$")

add_executable(s04_static_member data/static_member.cpp)
add_test(NAME s04_static_member COMMAND s04_static_member)
set_tests_properties(s04_static_member PROPERTIES PASS_REGULAR_EXPRESSION "^1 2 2\n$")

add_executable(s04_const_method data/const_method.cpp)
add_test(NAME s04_const_method COMMAND s04_const_method)
set_tests_properties(s04_const_method PROPERTIES PASS_REGULAR_EXPRESSION "^7 9\n$")

add_executable(s04_mutable_member data/mutable_member.cpp)
add_test(NAME s04_mutable_member COMMAND s04_mutable_member)
set_tests_properties(s04_mutable_member PROPERTIES PASS_REGULAR_EXPRESSION "^7 7 2\n$")

add_executable(s04_friend_access data/friend_access.cpp)
add_test(NAME s04_friend_access COMMAND s04_friend_access)
set_tests_properties(s04_friend_access PROPERTIES PASS_REGULAR_EXPRESSION "^7\n$")

add_executable(s04_comparison data/comparison.cpp)
add_test(NAME s04_comparison COMMAND s04_comparison)
set_tests_properties(s04_comparison PROPERTIES PASS_REGULAR_EXPRESSION "^1 0\n$")

add_executable(s04_destructor lifetime/destructor.cpp)
add_test(NAME s04_destructor COMMAND s04_destructor)
set_tests_properties(s04_destructor PROPERTIES PASS_REGULAR_EXPRESSION "^open1 open2 close2 close1 \n$")

add_executable(s04_copy lifetime/copy.cpp)
add_test(NAME s04_copy COMMAND s04_copy)
set_tests_properties(s04_copy PROPERTIES PASS_REGULAR_EXPRESSION "^7 8 9\n$")

add_executable(s04_no_copy lifetime/no_copy.cpp)
add_test(NAME s04_no_copy COMMAND s04_no_copy)
set_tests_properties(s04_no_copy PROPERTIES PASS_REGULAR_EXPRESSION "^1 0 0\n$")

add_executable(s04_move lifetime/move.cpp)
add_test(NAME s04_move COMMAND s04_move)
set_tests_properties(s04_move PROPERTIES PASS_REGULAR_EXPRESSION "^1 1 7\n$")

add_executable(s04_special lifetime/special.cpp)
add_test(NAME s04_special COMMAND s04_special)
set_tests_properties(s04_special PROPERTIES PASS_REGULAR_EXPRESSION "^copy assign move replace\n$")

add_executable(s04_handle lifetime/handle.cpp)
add_test(NAME s04_handle COMMAND s04_handle)
set_tests_properties(s04_handle PROPERTIES PASS_REGULAR_EXPRESSION "^1 2 2 1\n$")

add_executable(s04_protected_access polymorphism/protected_access.cpp)
add_test(NAME s04_protected_access COMMAND s04_protected_access)
set_tests_properties(s04_protected_access PROPERTIES PASS_REGULAR_EXPRESSION "^5\n$")

add_executable(s04_interface polymorphism/interface.cpp)
add_test(NAME s04_interface COMMAND s04_interface)
set_tests_properties(s04_interface PROPERTIES PASS_REGULAR_EXPRESSION "^9 6\n$")

add_executable(s04_virtual_destructor polymorphism/virtual_destructor.cpp)
add_test(NAME s04_virtual_destructor COMMAND s04_virtual_destructor)
set_tests_properties(s04_virtual_destructor PROPERTIES PASS_REGULAR_EXPRESSION "^scan base\n$")

add_executable(s04_factory polymorphism/factory.cpp)
add_test(NAME s04_factory COMMAND s04_factory)
set_tests_properties(s04_factory PROPERTIES PASS_REGULAR_EXPRESSION "^scan\n$")

add_executable(s04_composition polymorphism/composition.cpp)
add_test(NAME s04_composition COMMAND s04_composition)
set_tests_properties(s04_composition PROPERTIES PASS_REGULAR_EXPRESSION "^scan filter\n$")

# 以下是修订时新增的示例。
add_executable(s04_less_than data/less_than.cpp)
add_test(NAME s04_less_than COMMAND s04_less_than)
set_tests_properties(s04_less_than PROPERTIES PASS_REGULAR_EXPRESSION "^1 0 0\n$")

# 这个目标由两个源文件组成：main.cpp 使用 Counter，counter.cpp 实现 Counter。头文件不用写进来。
add_executable(s04_split data/split/main.cpp data/split/counter.cpp)
add_test(NAME s04_split COMMAND s04_split)
set_tests_properties(s04_split PROPERTIES PASS_REGULAR_EXPRESSION "^2\n$")

add_executable(s04_file_guard lifetime/file_guard.cpp)
add_test(NAME s04_file_guard COMMAND s04_file_guard)
set_tests_properties(s04_file_guard PROPERTIES PASS_REGULAR_EXPRESSION "^open close -1 open close 0 open close 2\n$")

add_executable(s04_deep_copy lifetime/deep_copy.cpp)
add_test(NAME s04_deep_copy COMMAND s04_deep_copy)
set_tests_properties(s04_deep_copy PROPERTIES PASS_REGULAR_EXPRESSION "^1 9 0\n$")

add_executable(s04_move_buffer lifetime/move_buffer.cpp)
add_test(NAME s04_move_buffer COMMAND s04_move_buffer)
set_tests_properties(s04_move_buffer PROPERTIES PASS_REGULAR_EXPRESSION "^1 1 1 1 1\n$")

add_executable(s04_rule_of_zero lifetime/rule_of_zero.cpp)
add_test(NAME s04_rule_of_zero COMMAND s04_rule_of_zero)
set_tests_properties(s04_rule_of_zero PROPERTIES PASS_REGULAR_EXPRESSION "^1 9 0 1\n$")

add_executable(s04_noexcept_grow lifetime/noexcept_grow.cpp)
add_test(NAME s04_noexcept_grow COMMAND s04_noexcept_grow)
set_tests_properties(s04_noexcept_grow PROPERTIES PASS_REGULAR_EXPRESSION "^grow: move move \n$")

add_executable(s04_rvalue_binding lifetime/rvalue_binding.cpp)
add_test(NAME s04_rvalue_binding COMMAND s04_rvalue_binding)
set_tests_properties(s04_rvalue_binding PROPERTIES PASS_REGULAR_EXPRESSION "^left right right left \n$")

add_executable(s04_return_value lifetime/return_value.cpp)
add_test(NAME s04_return_value COMMAND s04_return_value)
set_tests_properties(s04_return_value PROPERTIES PASS_REGULAR_EXPRESSION "^make end\n$")

add_executable(s04_base_init polymorphism/base_init.cpp)
add_test(NAME s04_base_init COMMAND s04_base_init)
set_tests_properties(s04_base_init PROPERTIES PASS_REGULAR_EXPRESSION "^base:scan scan:3 ~scan ~base\n$")

add_executable(s04_slicing polymorphism/slicing.cpp)
add_test(NAME s04_slicing COMMAND s04_slicing)
set_tests_properties(s04_slicing PROPERTIES PASS_REGULAR_EXPRESSION "^base scan\n$")

# 对象的大小与机器有关，这里只核对打印出了三个正整数。
add_executable(s04_vptr_size polymorphism/vptr_size.cpp)
add_test(NAME s04_vptr_size COMMAND s04_vptr_size)
set_tests_properties(s04_vptr_size PROPERTIES PASS_REGULAR_EXPRESSION "^[1-9][0-9]* [1-9][0-9]* [1-9][0-9]*\n$")

# 这个程序是故意写错的：它演示浅拷贝造成的重复释放。
# EXCLUDE_FROM_ALL 让它不参加默认构建，它也不登记测试。-fsanitize=address 打开地址检查器。
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_executable(s04_bad_shallow_copy EXCLUDE_FROM_ALL errors/shallow_copy.cpp)
    target_compile_options(s04_bad_shallow_copy PRIVATE -g -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(s04_bad_shallow_copy PRIVATE -fsanitize=address)
endif()
