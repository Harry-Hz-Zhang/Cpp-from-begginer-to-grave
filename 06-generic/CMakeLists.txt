# 登记顺序与讲义的讲解顺序一致。原有示例的输出核对规则没有改动。

# ---- 开篇 ----
add_executable(s06_grades values/grades.cpp)
add_test(NAME s06_grades COMMAND s06_grades)
set_tests_properties(s06_grades PROPERTIES PASS_REGULAR_EXPRESSION "^score=0\nmissing\nscore=7\n$")

# ---- 第 1 篇：模板基础 ----
add_executable(s06_three_times templates/three_times.cpp)
add_test(NAME s06_three_times COMMAND s06_three_times)
set_tests_properties(s06_three_times PROPERTIES PASS_REGULAR_EXPRESSION "^9 2[.]25 6[.]25 4\n$")

add_executable(s06_square_of templates/square_of.cpp)
add_test(NAME s06_square_of COMMAND s06_square_of)
set_tests_properties(s06_square_of PROPERTIES PASS_REGULAR_EXPRESSION "^9 2[.]25 *\n$")

add_executable(s06_column templates/column.cpp)
add_test(NAME s06_column COMMAND s06_column)
set_tests_properties(s06_column PROPERTIES PASS_REGULAR_EXPRESSION "^7 cat\n$")

add_executable(s06_ctad templates/ctad.cpp)
add_test(NAME s06_ctad COMMAND s06_ctad)
set_tests_properties(s06_ctad PROPERTIES PASS_REGULAR_EXPRESSION "^1[.]5 3 2 1\n$")

add_executable(s06_fixed templates/fixed.cpp)
add_test(NAME s06_fixed COMMAND s06_fixed)
set_tests_properties(s06_fixed PROPERTIES PASS_REGULAR_EXPRESSION "^2 3 *\n$")

add_executable(s06_specialize templates/specialize.cpp)
add_test(NAME s06_specialize COMMAND s06_specialize)
set_tests_properties(s06_specialize PROPERTIES PASS_REGULAR_EXPRESSION "^4 3\n$")

add_executable(s06_hash_specialize templates/hash_specialize.cpp)
add_test(NAME s06_hash_specialize COMMAND s06_hash_specialize)
set_tests_properties(s06_hash_specialize PROPERTIES PASS_REGULAR_EXPRESSION "^10\n$")

add_executable(s06_partial_specialize templates/partial_specialize.cpp)
add_test(NAME s06_partial_specialize COMMAND s06_partial_specialize)
set_tests_properties(s06_partial_specialize PROPERTIES PASS_REGULAR_EXPRESSION "^value pointer vector\n$")

add_executable(s06_member_type templates/member_type.cpp)
add_test(NAME s06_member_type COMMAND s06_member_type)
set_tests_properties(s06_member_type PROPERTIES PASS_REGULAR_EXPRESSION "^7\nA\n$")

add_executable(s06_dependent_name templates/dependent_name.cpp)
add_test(NAME s06_dependent_name COMMAND s06_dependent_name)
set_tests_properties(s06_dependent_name PROPERTIES PASS_REGULAR_EXPRESSION "^7 cat \n$")

add_executable(s06_dispatch templates/dispatch.cpp)
add_test(NAME s06_dispatch COMMAND s06_dispatch)
set_tests_properties(s06_dispatch PROPERTIES PASS_REGULAR_EXPRESSION "^5 2 *\n$")

add_executable(s06_constraint templates/constraint.cpp)
add_test(NAME s06_constraint COMMAND s06_constraint)
set_tests_properties(s06_constraint PROPERTIES PASS_REGULAR_EXPRESSION "^4 *\n$")

add_executable(s06_concept_define templates/concept_define.cpp)
add_test(NAME s06_concept_define COMMAND s06_concept_define)
set_tests_properties(s06_concept_define PROPERTIES PASS_REGULAR_EXPRESSION "^2 3 1 0\n$")

add_executable(s06_decay templates/decay.cpp)
add_test(NAME s06_decay COMMAND s06_decay)
set_tests_properties(s06_decay PROPERTIES PASS_REGULAR_EXPRESSION "^1 1\n$")

add_executable(s06_static_check templates/static_check.cpp)
add_test(NAME s06_static_check COMMAND s06_static_check)
set_tests_properties(s06_static_check PROPERTIES PASS_REGULAR_EXPRESSION "^8 0\n$")

add_executable(s06_enable_if templates/enable_if.cpp)
add_test(NAME s06_enable_if COMMAND s06_enable_if)
set_tests_properties(s06_enable_if PROPERTIES PASS_REGULAR_EXPRESSION "^10 4 4\n$")

# ---- 第 2 篇：参数包、可调用对象与进阶写法 ----
add_executable(s06_functor templates/functor.cpp)
add_test(NAME s06_functor COMMAND s06_functor)
set_tests_properties(s06_functor PROPERTIES PASS_REGULAR_EXPRESSION "^1 0\n$")

add_executable(s06_callback templates/callback.cpp)
add_test(NAME s06_callback COMMAND s06_callback)
set_tests_properties(s06_callback PROPERTIES PASS_REGULAR_EXPRESSION "^row=0\nrow=2\n$")

add_executable(s06_callable_param templates/callable_param.cpp)
add_test(NAME s06_callable_param COMMAND s06_callable_param)
set_tests_properties(s06_callable_param PROPERTIES PASS_REGULAR_EXPRESSION "^3 7 4 4\n$")

add_executable(s06_immediate templates/immediate.cpp)
add_test(NAME s06_immediate COMMAND s06_immediate)
set_tests_properties(s06_immediate PROPERTIES PASS_REGULAR_EXPRESSION "^take=3\n$")

add_executable(s06_generic_lambda templates/generic_lambda.cpp)
add_test(NAME s06_generic_lambda COMMAND s06_generic_lambda)
set_tests_properties(s06_generic_lambda PROPERTIES PASS_REGULAR_EXPRESSION "^7 cat 3\n$")

add_executable(s06_pack templates/pack.cpp)
add_test(NAME s06_pack COMMAND s06_pack)
set_tests_properties(s06_pack PROPERTIES PASS_REGULAR_EXPRESSION "^count=3 sum=12\ncount=0 sum=0\n$")

add_executable(s06_pack_call templates/pack_call.cpp)
add_test(NAME s06_pack_call COMMAND s06_pack_call)
set_tests_properties(s06_pack_call PROPERTIES PASS_REGULAR_EXPRESSION "^2 args: 7 cat\n$")

add_executable(s06_fold_forms templates/fold_forms.cpp)
add_test(NAME s06_fold_forms COMMAND s06_fold_forms)
set_tests_properties(s06_fold_forms PROPERTIES PASS_REGULAR_EXPRESSION "^3 3\n$")

add_executable(s06_tuple templates/tuple.cpp)
add_test(NAME s06_tuple COMMAND s06_tuple)
set_tests_properties(s06_tuple PROPERTIES PASS_REGULAR_EXPRESSION "^books 7\nbooks 7\n$")

add_executable(s06_mini_hash templates/mini_hash.cpp)
add_test(NAME s06_mini_hash COMMAND s06_mini_hash)
set_tests_properties(s06_mini_hash PROPERTIES PASS_REGULAR_EXPRESSION "^10 1\n$")

add_executable(s06_forward_why templates/forward_why.cpp)
add_test(NAME s06_forward_why COMMAND s06_forward_why)
set_tests_properties(s06_forward_why PROPERTIES PASS_REGULAR_EXPRESSION "^copy move copy \n$")

add_executable(s06_forward templates/forward.cpp)
add_test(NAME s06_forward COMMAND s06_forward)
set_tests_properties(s06_forward PROPERTIES PASS_REGULAR_EXPRESSION "^left\nleft\nleft\nright\n$")

add_executable(s06_consume templates/consume.cpp)
add_test(NAME s06_consume COMMAND s06_consume)
set_tests_properties(s06_consume PROPERTIES PASS_REGULAR_EXPRESSION "^7 *\n$")

add_executable(s06_crtp templates/crtp.cpp)
add_test(NAME s06_crtp COMMAND s06_crtp)
set_tests_properties(s06_crtp PROPERTIES PASS_REGULAR_EXPRESSION "^5 8 1\n$")

# ---- 第 3 篇：表示「没有」「几选一」和「可能失败」的类型 ----
add_executable(s06_missing values/missing.cpp)
add_test(NAME s06_missing COMMAND s06_missing)
set_tests_properties(s06_missing PROPERTIES PASS_REGULAR_EXPRESSION "^0 -1 *\n$")

add_executable(s06_optional_return values/optional_return.cpp)
add_test(NAME s06_optional_return COMMAND s06_optional_return)
set_tests_properties(s06_optional_return PROPERTIES PASS_REGULAR_EXPRESSION "^found 0 missing\n$")

add_executable(s06_cell values/cell.cpp)
add_test(NAME s06_cell COMMAND s06_cell)
set_tests_properties(s06_cell PROPERTIES PASS_REGULAR_EXPRESSION "^7 cat *\n$")

add_executable(s06_alternatives values/alternatives.cpp)
add_test(NAME s06_alternatives COMMAND s06_alternatives)
set_tests_properties(s06_alternatives PROPERTIES PASS_REGULAR_EXPRESSION "^7\n0\ncat\n$")

add_executable(s06_get_if values/get_if.cpp)
add_test(NAME s06_get_if COMMAND s06_get_if)
set_tests_properties(s06_get_if PROPERTIES PASS_REGULAR_EXPRESSION "^cat not int 1\n$")

add_executable(s06_result values/result.cpp)
add_test(NAME s06_result COMMAND s06_result)
set_tests_properties(s06_result PROPERTIES PASS_REGULAR_EXPRESSION "^dim=768 error=empty text\n$")

add_executable(s06_bind_struct values/bind_struct.cpp)
add_test(NAME s06_bind_struct COMMAND s06_bind_struct)
set_tests_properties(s06_bind_struct PROPERTIES PASS_REGULAR_EXPRESSION "^7 0[.]5 3 1\n$")

add_executable(s06_trailing_return values/trailing_return.cpp)
add_test(NAME s06_trailing_return COMMAND s06_trailing_return)
set_tests_properties(s06_trailing_return PROPERTIES PASS_REGULAR_EXPRESSION "^7 3 8\n$")

add_executable(s06_spaceship values/spaceship.cpp)
add_test(NAME s06_spaceship COMMAND s06_spaceship)
set_tests_properties(s06_spaceship PROPERTIES PASS_REGULAR_EXPRESSION "^100 1\n$")

# ---- 第 4 篇：错误处理与宏 ----
add_executable(s06_throw_catch errors/throw_catch.cpp)
add_test(NAME s06_throw_catch COMMAND s06_throw_catch)
set_tests_properties(s06_throw_catch PROPERTIES PASS_REGULAR_EXPRESSION "^8 invalid: dim must be positive [|] other: dim too large\n$")

add_executable(s06_unwind values/unwind.cpp)
add_test(NAME s06_unwind COMMAND s06_unwind)
set_tests_properties(s06_unwind PROPERTIES PASS_REGULAR_EXPRESSION "^release caught *\n$")

add_executable(s06_own_exception errors/own_exception.cpp)
add_test(NAME s06_own_exception COMMAND s06_own_exception)
set_tests_properties(s06_own_exception PROPERTIES PASS_REGULAR_EXPRESSION "^8 storage: bad page id\n$")

add_executable(s06_entry_catch errors/entry_catch.cpp)
add_test(NAME s06_entry_catch COMMAND s06_entry_catch)
set_tests_properties(s06_entry_catch PROPERTIES PASS_REGULAR_EXPRESSION "^begin, insert 7, commit\nbegin, rollback [(]negative row[)]\n$")

add_executable(s06_mini_status errors/mini_status.cpp)
add_test(NAME s06_mini_status COMMAND s06_mini_status)
set_tests_properties(s06_mini_status PROPERTIES PASS_REGULAR_EXPRESSION "^1 0 no table cats\n$")

add_executable(s06_status_or errors/status_or.cpp)
add_test(NAME s06_status_or COMMAND s06_status_or)
set_tests_properties(s06_status_or PROPERTIES PASS_REGULAR_EXPRESSION "^1 32 0 empty dim\n$")

add_executable(s06_assertion errors/assertion.cpp)
add_test(NAME s06_assertion COMMAND s06_assertion)
set_tests_properties(s06_assertion PROPERTIES PASS_REGULAR_EXPRESSION "^4\n$")

add_executable(s06_macro values/macro.cpp)
add_test(NAME s06_macro COMMAND s06_macro)
set_tests_properties(s06_macro PROPERTIES PASS_REGULAR_EXPRESSION "^9 *\n$")

add_executable(s06_macro_fn errors/macro_fn.cpp)
add_test(NAME s06_macro_fn COMMAND s06_macro_fn)
set_tests_properties(s06_macro_fn PROPERTIES PASS_REGULAR_EXPRESSION "^5 9\n$")

add_executable(s06_stringify errors/stringify.cpp)
add_test(NAME s06_stringify COMMAND s06_stringify)
set_tests_properties(s06_stringify PROPERTIES PASS_REGULAR_EXPRESSION "^rows [*] 2 = 6\nrows > 5 = 0\n$")

add_executable(s06_macro_block errors/macro_block.cpp)
add_test(NAME s06_macro_block COMMAND s06_macro_block)
set_tests_properties(s06_macro_block PROPERTIES PASS_REGULAR_EXPRESSION "^bad quiet\n$")

add_executable(s06_return_if_error errors/return_if_error.cpp)
add_test(NAME s06_return_if_error COMMAND s06_return_if_error)
set_tests_properties(s06_return_if_error PROPERTIES PASS_REGULAR_EXPRESSION "^insert7 1 negative row [|] insert7 1 negative row\n$")

add_executable(s06_assign_or_return errors/assign_or_return.cpp)
add_test(NAME s06_assign_or_return COMMAND s06_assign_or_return)
set_tests_properties(s06_assign_or_return PROPERTIES PASS_REGULAR_EXPRESSION "^dim8 1 bad dim [|] dim8 1 bad dim\n$")
