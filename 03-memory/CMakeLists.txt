add_executable(s03_pointer address/pointer.cpp)
add_test(NAME s03_pointer COMMAND s03_pointer)
set_tests_properties(s03_pointer PROPERTIES PASS_REGULAR_EXPRESSION "^0x[0-9a-fA-F]+ 0x[0-9a-fA-F]+\nrow=9\n$")

add_executable(s03_rebind address/rebind.cpp)
add_test(NAME s03_rebind COMMAND s03_rebind)
set_tests_properties(s03_rebind PROPERTIES PASS_REGULAR_EXPRESSION "^9 12 9\n$")

add_executable(s03_reference address/reference.cpp)
add_test(NAME s03_reference COMMAND s03_reference)
set_tests_properties(s03_reference PROPERTIES PASS_REGULAR_EXPRESSION "^copy=8\n7 8\n$")

add_executable(s03_auto_ref address/auto_ref.cpp)
add_test(NAME s03_auto_ref COMMAND s03_auto_ref)
set_tests_properties(s03_auto_ref PROPERTIES PASS_REGULAR_EXPRESSION "^7 8 9\n$")

add_executable(s03_readonly address/readonly.cpp)
add_test(NAME s03_readonly COMMAND s03_readonly)
set_tests_properties(s03_readonly PROPERTIES PASS_REGULAR_EXPRESSION "^7 8\nfirst=8\nsecond=12\n$")

add_executable(s03_locked address/locked.cpp)
add_test(NAME s03_locked COMMAND s03_locked)
set_tests_properties(s03_locked PROPERTIES PASS_REGULAR_EXPRESSION "^7 9\n$")

add_executable(s03_offset address/offset.cpp)
add_test(NAME s03_offset COMMAND s03_offset)
set_tests_properties(s03_offset PROPERTIES PASS_REGULAR_EXPRESSION "^4 4\nbytes per float=[1-9][0-9]*\n$")

add_executable(s03_array_extent address/array_extent.cpp)
add_test(NAME s03_array_extent COMMAND s03_array_extent)
set_tests_properties(s03_array_extent PROPERTIES PASS_REGULAR_EXPRESSION "^3 3 2\n$")

add_executable(s03_array_parameter address/array_parameter.cpp)
add_test(NAME s03_array_parameter COMMAND s03_array_parameter)
set_tests_properties(s03_array_parameter PROPERTIES PASS_REGULAR_EXPRESSION "^6 15\n$")

add_executable(s03_cursor address/cursor.cpp)
add_test(NAME s03_cursor COMMAND s03_cursor)
set_tests_properties(s03_cursor PROPERTIES PASS_REGULAR_EXPRESSION "^A B\n$")

add_executable(s03_indirect address/indirect.cpp)
add_test(NAME s03_indirect COMMAND s03_indirect)
set_tests_properties(s03_indirect PROPERTIES PASS_REGULAR_EXPRESSION "^7 12\n$")

add_executable(s03_void_pointer address/void_pointer.cpp)
add_test(NAME s03_void_pointer COMMAND s03_void_pointer)
set_tests_properties(s03_void_pointer PROPERTIES PASS_REGULAR_EXPRESSION "^7\n$")

add_executable(s03_stack lifetime/stack.cpp)
add_test(NAME s03_stack COMMAND s03_stack)
set_tests_properties(s03_stack PROPERTIES PASS_REGULAR_EXPRESSION "^1:1 1:2 \n$")

add_executable(s03_frames lifetime/frames.cpp)
add_test(NAME s03_frames COMMAND s03_frames)
set_tests_properties(s03_frames PROPERTIES PASS_REGULAR_EXPRESSION "^in2 in1 in0 out0 out1 out2 done\n$")

add_executable(s03_heap lifetime/heap.cpp)
add_test(NAME s03_heap COMMAND s03_heap)
set_tests_properties(s03_heap PROPERTIES PASS_REGULAR_EXPRESSION "^row=7\n$")

add_executable(s03_array_heap lifetime/array_heap.cpp)
add_test(NAME s03_array_heap COMMAND s03_array_heap)
set_tests_properties(s03_array_heap PROPERTIES PASS_REGULAR_EXPRESSION "^3 5 7\n$")

add_executable(s03_unique owner/unique.cpp)
add_test(NAME s03_unique COMMAND s03_unique)
set_tests_properties(s03_unique PROPERTIES PASS_REGULAR_EXPRESSION "^empty=1 row=7\n$")

add_executable(s03_borrow owner/borrow.cpp)
add_test(NAME s03_borrow COMMAND s03_borrow)
set_tests_properties(s03_borrow PROPERTIES PASS_REGULAR_EXPRESSION "^7 7\n$")

add_executable(s03_shared owner/shared.cpp)
add_test(NAME s03_shared COMMAND s03_shared)
set_tests_properties(s03_shared PROPERTIES PASS_REGULAR_EXPRESSION "^1 2 1\n$")

add_executable(s03_weak owner/weak.cpp)
add_test(NAME s03_weak COMMAND s03_weak)
set_tests_properties(s03_weak PROPERTIES PASS_REGULAR_EXPRESSION "^7 expired=1\n$")

add_executable(s03_span view/span.cpp)
add_test(NAME s03_span COMMAND s03_span)
set_tests_properties(s03_span PROPERTIES PASS_REGULAR_EXPRESSION "^2 4 9\n$")

add_executable(s03_mutable_span view/mutable_span.cpp)
add_test(NAME s03_mutable_span COMMAND s03_mutable_span)
set_tests_properties(s03_mutable_span PROPERTIES PASS_REGULAR_EXPRESSION "^2 8 12\n$")

add_executable(s03_row_slice view/row_slice.cpp)
add_test(NAME s03_row_slice COMMAND s03_row_slice)
set_tests_properties(s03_row_slice PROPERTIES PASS_REGULAR_EXPRESSION "^4 5 6 \n$")

add_executable(s03_bytes view/bytes.cpp)
add_test(NAME s03_bytes COMMAND s03_bytes)
set_tests_properties(s03_bytes PROPERTIES PASS_REGULAR_EXPRESSION "^3 1\n$")

add_executable(s03_function_pointer address/function_pointer.cpp)
add_test(NAME s03_function_pointer COMMAND s03_function_pointer)
set_tests_properties(s03_function_pointer PROPERTIES PASS_REGULAR_EXPRESSION "^9 6\n$")

# 以下是修订时新增的示例。前三个让对象的创建和销毁在屏幕上可见。
add_executable(s03_scope_object lifetime/scope_object.cpp)
add_test(NAME s03_scope_object COMMAND s03_scope_object)
set_tests_properties(s03_scope_object PROPERTIES PASS_REGULAR_EXPRESSION "^open1 use1 close1 end\n$")

add_executable(s03_object_heap lifetime/object_heap.cpp)
add_test(NAME s03_object_heap COMMAND s03_object_heap)
set_tests_properties(s03_object_heap PROPERTIES PASS_REGULAR_EXPRESSION "^open1 use1 close1 end\n$")

add_executable(s03_unique_object owner/unique_object.cpp)
add_test(NAME s03_unique_object COMMAND s03_unique_object)
set_tests_properties(s03_unique_object PROPERTIES PASS_REGULAR_EXPRESSION "^open2 use2 close2 end\n$")

add_executable(s03_sink owner/sink.cpp)
add_test(NAME s03_sink COMMAND s03_sink)
set_tests_properties(s03_sink PROPERTIES PASS_REGULAR_EXPRESSION "^open7 peek7 still=1 consume7 close7 still=0\n$")

add_executable(s03_deleter owner/deleter.cpp)
add_test(NAME s03_deleter COMMAND s03_deleter)
set_tests_properties(s03_deleter PROPERTIES PASS_REGULAR_EXPRESSION "^written closing done\n$")

add_executable(s03_shared_object owner/shared_object.cpp)
add_test(NAME s03_shared_object COMMAND s03_shared_object)
set_tests_properties(s03_shared_object PROPERTIES PASS_REGULAR_EXPRESSION "^open7 1 2 1 close7 end\n$")

add_executable(s03_shared_param owner/shared_param.cpp)
add_test(NAME s03_shared_param COMMAND s03_shared_param)
set_tests_properties(s03_shared_param PROPERTIES PASS_REGULAR_EXPRESSION "^open7 2 1 close7 end\n$")

add_executable(s03_cycle_fixed owner/cycle_fixed.cpp)
add_test(NAME s03_cycle_fixed COMMAND s03_cycle_fixed)
set_tests_properties(s03_cycle_fixed PROPERTIES PASS_REGULAR_EXPRESSION "^1 1 free2 free1 end\n$")

# 容量的具体数字由标准库决定，这里只核对元素确实搬了家。
add_executable(s03_invalidate view/invalidate.cpp)
add_test(NAME s03_invalidate COMMAND s03_invalidate)
set_tests_properties(s03_invalidate PROPERTIES PASS_REGULAR_EXPRESSION "^moved=1 stale=1 size=1\n$")

add_executable(s03_temporary view/temporary.cpp)
add_test(NAME s03_temporary COMMAND s03_temporary)
set_tests_properties(s03_temporary PROPERTIES PASS_REGULAR_EXPRESSION "^make1 1 gone1 next make2 kept2 gone2 end\n$")

# 进阶选读。对齐和大小的具体数字与机器有关，所以只核对最后一项：地址确实是 64 的倍数。
add_executable(s03_align advanced/align.cpp)
add_test(NAME s03_align COMMAND s03_align)
set_tests_properties(s03_align PROPERTIES PASS_REGULAR_EXPRESSION "^[1-9][0-9]* [1-9][0-9]* 64 64 1\n$")

add_executable(s03_placement advanced/placement.cpp)
add_test(NAME s03_placement COMMAND s03_placement)
set_tests_properties(s03_placement PROPERTIES PASS_REGULAR_EXPRESSION "^room open3 use3 close3 end\n$")

# mmap 是 macOS 和 Linux 提供的系统调用，Windows 上没有同名函数。
if(UNIX)
    add_executable(s03_map_file advanced/map_file.cpp)
    add_test(NAME s03_map_file COMMAND s03_map_file)
    set_tests_properties(s03_map_file PROPERTIES PASS_REGULAR_EXPRESSION "^rows\n$")
endif()

# 下面的程序是故意写错的，用来观察错误现象。它们有三点与上面不同：
# 一、EXCLUDE_FROM_ALL 让它们不参加默认构建，只有点名构建时才会编译。
# 二、它们不登记测试，因为运行结果本来就是报错。
# 三、前四个加了 -fsanitize=address，让地址检查器在出错的那一行拦住程序。
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_executable(s03_bad_use_after_delete EXCLUDE_FROM_ALL errors/use_after_delete.cpp)
    target_compile_options(s03_bad_use_after_delete PRIVATE -g -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(s03_bad_use_after_delete PRIVATE -fsanitize=address)

    add_executable(s03_bad_out_of_bounds EXCLUDE_FROM_ALL errors/out_of_bounds.cpp)
    target_compile_options(s03_bad_out_of_bounds PRIVATE -g -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(s03_bad_out_of_bounds PRIVATE -fsanitize=address)

    add_executable(s03_bad_dangling_local EXCLUDE_FROM_ALL errors/dangling_local.cpp)
    target_compile_options(s03_bad_dangling_local PRIVATE -g -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(s03_bad_dangling_local PRIVATE -fsanitize=address)

    add_executable(s03_bad_view_dangling EXCLUDE_FROM_ALL errors/view_dangling.cpp)
    target_compile_options(s03_bad_view_dangling PRIVATE -g -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(s03_bad_view_dangling PRIVATE -fsanitize=address)

    # 这两个演示泄漏。macOS 上的地址检查器不报告泄漏，所以不加检查器，改用系统自带的 leaks 命令观察。
    add_executable(s03_bad_leak EXCLUDE_FROM_ALL errors/leak.cpp)
    target_compile_options(s03_bad_leak PRIVATE -g)

    add_executable(s03_bad_cycle EXCLUDE_FROM_ALL errors/cycle.cpp)
    target_compile_options(s03_bad_cycle PRIVATE -g)
endif()
