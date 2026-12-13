add_executable(s02_hello values/hello.cpp)
add_test(NAME s02_hello COMMAND s02_hello)
set_tests_properties(s02_hello PROPERTIES PASS_REGULAR_EXPRESSION "^Rows: 3\n$")

add_executable(s02_variables values/variables.cpp)
add_test(NAME s02_variables COMMAND s02_variables)
set_tests_properties(s02_variables PROPERTIES PASS_REGULAR_EXPRESSION "^4 1[.]5 1 A\n$")

add_executable(s02_initialize values/initialize.cpp)
add_test(NAME s02_initialize COMMAND s02_initialize)
set_tests_properties(s02_initialize PROPERTIES PASS_REGULAR_EXPRESSION "^0 3 5\n$")

add_executable(s02_scope values/scope.cpp)
add_test(NAME s02_scope COMMAND s02_scope)
set_tests_properties(s02_scope PROPERTIES PASS_REGULAR_EXPRESSION "^2 5 2\n$")

add_executable(s02_deduction values/deduction.cpp)
add_test(NAME s02_deduction COMMAND s02_deduction)
set_tests_properties(s02_deduction PROPERTIES PASS_REGULAR_EXPRESSION "^3 3[.]5\n$")

add_executable(s02_row_id values/row_id.cpp)
add_test(NAME s02_row_id COMMAND s02_row_id)
set_tests_properties(s02_row_id PROPERTIES PASS_REGULAR_EXPRESSION "^row=7 bits=32\n$")

add_executable(s02_division values/division.cpp)
add_test(NAME s02_division COMMAND s02_division)
set_tests_properties(s02_division PROPERTIES PASS_REGULAR_EXPRESSION "^1 1 1[.]5\n$")

add_executable(s02_conversion values/conversion.cpp)
add_test(NAME s02_conversion COMMAND s02_conversion)
set_tests_properties(s02_conversion PROPERTIES PASS_REGULAR_EXPRESSION "^3 -3 3[.]75\n$")

add_executable(s02_unsigned_count values/unsigned_count.cpp)
add_test(NAME s02_unsigned_count COMMAND s02_unsigned_count)
set_tests_properties(s02_unsigned_count PROPERTIES PASS_REGULAR_EXPRESSION "^255 0\n$")

add_executable(s02_text values/text.cpp)
add_test(NAME s02_text COMMAND s02_text)
set_tests_properties(s02_text PROPERTIES PASS_REGULAR_EXPRESSION "^row7 4 r\n$")

add_executable(s02_characters values/characters.cpp)
add_test(NAME s02_characters COMMAND s02_characters)
set_tests_properties(s02_characters PROPERTIES PASS_REGULAR_EXPRESSION "^2 3 1\n$")

add_executable(s02_precedence values/precedence.cpp)
add_test(NAME s02_precedence COMMAND s02_precedence)
set_tests_properties(s02_precedence PROPERTIES PASS_REGULAR_EXPRESSION "^11 15\n$")

add_executable(s02_filter flow/filter.cpp)
add_test(NAME s02_filter COMMAND s02_filter)
set_tests_properties(s02_filter PROPERTIES PASS_REGULAR_EXPRESSION "^include\n$")

add_executable(s02_short_circuit flow/short_circuit.cpp)
add_test(NAME s02_short_circuit COMMAND s02_short_circuit)
set_tests_properties(s02_short_circuit PROPERTIES PASS_REGULAR_EXPRESSION "^skip\n$")

add_executable(s02_metric flow/metric.cpp)
add_test(NAME s02_metric COMMAND s02_metric)
set_tests_properties(s02_metric PROPERTIES PASS_REGULAR_EXPRESSION "^squared distance\n$")

add_executable(s02_counter flow/counter.cpp)
add_test(NAME s02_counter COMMAND s02_counter)
set_tests_properties(s02_counter PROPERTIES PASS_REGULAR_EXPRESSION "^2 3 4 4\n$")

add_executable(s02_coordinates flow/coordinates.cpp)
add_test(NAME s02_coordinates COMMAND s02_coordinates)
set_tests_properties(s02_coordinates PROPERTIES PASS_REGULAR_EXPRESSION "^0=2 1=4 2=6 \n$")

add_executable(s02_matrix flow/matrix.cpp)
add_test(NAME s02_matrix COMMAND s02_matrix)
set_tests_properties(s02_matrix PROPERTIES PASS_REGULAR_EXPRESSION "^6 15\n$")

add_executable(s02_nearest flow/nearest.cpp)
add_test(NAME s02_nearest COMMAND s02_nearest)
set_tests_properties(s02_nearest PROPERTIES PASS_REGULAR_EXPRESSION "^best=2\n$")

add_executable(s02_scan flow/scan.cpp)
add_test(NAME s02_scan COMMAND s02_scan)
set_tests_properties(s02_scan PROPERTIES PASS_REGULAR_EXPRESSION "^0 2 \n$")

add_executable(s02_do_while flow/do_while.cpp)
add_test(NAME s02_do_while COMMAND s02_do_while)
set_tests_properties(s02_do_while PROPERTIES PASS_REGULAR_EXPRESSION "^0 1\n$")

add_executable(s02_square functions/square.cpp)
add_test(NAME s02_square COMMAND s02_square)
set_tests_properties(s02_square PROPERTIES PASS_REGULAR_EXPRESSION "^25\n$")

add_executable(s02_early_return functions/early_return.cpp)
add_test(NAME s02_early_return COMMAND s02_early_return)
set_tests_properties(s02_early_return PROPERTIES PASS_REGULAR_EXPRESSION "^1 -1\n$")

add_executable(s02_overload functions/overload.cpp)
add_test(NAME s02_overload COMMAND s02_overload)
set_tests_properties(s02_overload PROPERTIES PASS_REGULAR_EXPRESSION "^one row: 3 two rows: 3 4\n$")

add_executable(s02_defaults functions/defaults.cpp)
add_test(NAME s02_defaults COMMAND s02_defaults)
set_tests_properties(s02_defaults PROPERTIES PASS_REGULAR_EXPRESSION "^10 3\n$")

add_executable(s02_bitmap bits/bitmap.cpp)
add_test(NAME s02_bitmap COMMAND s02_bitmap)
set_tests_properties(s02_bitmap PROPERTIES PASS_REGULAR_EXPRESSION "^8 1 0\n$")

add_executable(s02_pack bits/pack.cpp)
add_test(NAME s02_pack COMMAND s02_pack)
set_tests_properties(s02_pack PROPERTIES PASS_REGULAR_EXPRESSION "^2 7\n$")

# ---- 以下是修订时新增的示例，顺序与讲义一致 ----

# 第 1 篇：值与类型
add_executable(s02_type_matters values/type_matters.cpp)
add_test(NAME s02_type_matters COMMAND s02_type_matters)
set_tests_properties(s02_type_matters PROPERTIES PASS_REGULAR_EXPRESSION "^3 3[.]5 4 8\n$")

add_executable(s02_narrowing values/narrowing.cpp)
add_test(NAME s02_narrowing COMMAND s02_narrowing)
set_tests_properties(s02_narrowing PROPERTIES PASS_REGULAR_EXPRESSION "^3 1[.]5 3\n$")

# 最后四个字符取决于处理器的字节顺序，所以两种顺序都接受。
add_executable(s02_casts values/casts.cpp)
add_test(NAME s02_casts COMMAND s02_casts)
set_tests_properties(s02_casts PROPERTIES PASS_REGULAR_EXPRESSION "^3 9 (DCBA|ABCD)\n$")

add_executable(s02_constexpr_fn values/constexpr_fn.cpp)
add_test(NAME s02_constexpr_fn COMMAND s02_constexpr_fn)
set_tests_properties(s02_constexpr_fn PROPERTIES PASS_REGULAR_EXPRESSION "^9 16 8\n$")

# 这两个程序要从键盘读入。测试时没有人敲键盘，所以用管道把一行文字送给程序的标准输入。
add_executable(s02_input_sum values/input_sum.cpp)
add_executable(s02_input_line values/input_line.cpp)
if(UNIX)
    add_test(NAME s02_input_sum COMMAND sh -c "echo '3 4' | \"$<TARGET_FILE:s02_input_sum>\"")
    set_tests_properties(s02_input_sum PROPERTIES PASS_REGULAR_EXPRESSION "^two numbers: sum=7\n$")

    add_test(NAME s02_input_line COMMAND sh -c "echo 'top k results' | \"$<TARGET_FILE:s02_input_line>\"")
    set_tests_properties(s02_input_line PROPERTIES PASS_REGULAR_EXPRESSION "^\\[top\\] \\[ k results\\]\n$")
endif()

# 第 2 篇：条件、循环与数组
add_executable(s02_if_init flow/if_init.cpp)
add_test(NAME s02_if_init COMMAND s02_if_init)
set_tests_properties(s02_if_init PROPERTIES PASS_REGULAR_EXPRESSION "^found 2 missing\n$")

add_executable(s02_enum_plain flow/enum_plain.cpp)
add_test(NAME s02_enum_plain COMMAND s02_enum_plain)
set_tests_properties(s02_enum_plain PROPERTIES PASS_REGULAR_EXPRESSION "^1 7 1 1\n$")

# 第 3 篇：函数
add_executable(s02_recursion functions/recursion.cpp)
add_test(NAME s02_recursion COMMAND s02_recursion)
set_tests_properties(s02_recursion PROPERTIES PASS_REGULAR_EXPRESSION "^10\n$")

add_executable(s02_fn_pointer functions/fn_pointer.cpp)
add_test(NAME s02_fn_pointer COMMAND s02_fn_pointer)
set_tests_properties(s02_fn_pointer PROPERTIES PASS_REGULAR_EXPRESSION "^7 12\n$")

add_executable(s02_static_kinds functions/static_kinds.cpp)
add_test(NAME s02_static_kinds COMMAND s02_static_kinds)
set_tests_properties(s02_static_kinds PROPERTIES PASS_REGULAR_EXPRESSION "^10 3 4\n$")

add_executable(s02_global_scope functions/global_scope.cpp)
add_test(NAME s02_global_scope COMMAND s02_global_scope)
set_tests_properties(s02_global_scope PROPERTIES PASS_REGULAR_EXPRESSION "^engine global\n$")

add_executable(s02_nodiscard functions/nodiscard.cpp)
add_test(NAME s02_nodiscard COMMAND s02_nodiscard)
set_tests_properties(s02_nodiscard PROPERTIES PASS_REGULAR_EXPRESSION "^1\n$")

# 第 4 篇：符号速查
add_executable(s02_same_symbol symbols/same_symbol.cpp)
add_test(NAME s02_same_symbol COMMAND s02_same_symbol)
set_tests_properties(s02_same_symbol PROPERTIES PASS_REGULAR_EXPRESSION "^4 1 1 0\n$")

add_executable(s02_peek_ahead symbols/peek_ahead.cpp)
add_test(NAME s02_peek_ahead COMMAND s02_peek_ahead)
set_tests_properties(s02_peek_ahead PROPERTIES PASS_REGULAR_EXPRESSION "^16 3 3\n$")

# 第 5 篇：位运算（选读）
add_executable(s02_xor bits/xor.cpp)
add_test(NAME s02_xor COMMAND s02_xor)
set_tests_properties(s02_xor PROPERTIES PASS_REGULAR_EXPRESSION "^6 0 5\n$")

add_executable(s02_wide_shift bits/wide_shift.cpp)
add_test(NAME s02_wide_shift COMMAND s02_wide_shift)
set_tests_properties(s02_wide_shift PROPERTIES PASS_REGULAR_EXPRESSION "^1099511627776 1 255\n$")
