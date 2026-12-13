# 登记顺序与讲义的讲解顺序一致，方便在 CLion 的目标列表里按顺序找到示例。

# ---- 第 1 篇：把一批数据放进容器 ----
add_executable(s05_initialize rows/initialize.cpp)
add_test(NAME s05_initialize COMMAND s05_initialize)
set_tests_properties(s05_initialize PROPERTIES PASS_REGULAR_EXPRESSION "^3 7\n2 3\n$")

add_executable(s05_sequence rows/sequence.cpp)
add_test(NAME s05_sequence COMMAND s05_sequence)
set_tests_properties(s05_sequence PROPERTIES PASS_REGULAR_EXPRESSION "^3 2 4 *\n$")

add_executable(s05_capacity rows/capacity.cpp)
add_test(NAME s05_capacity COMMAND s05_capacity)
set_tests_properties(s05_capacity PROPERTIES PASS_REGULAR_EXPRESSION "^0 1 3 *\n$")

add_executable(s05_append rows/append.cpp)
add_test(NAME s05_append COMMAND s05_append)
set_tests_properties(s05_append PROPERTIES PASS_REGULAR_EXPRESSION "^price 7\nstock 3\n$")

add_executable(s05_emplace rows/emplace.cpp)
add_test(NAME s05_emplace COMMAND s05_emplace)
set_tests_properties(s05_emplace PROPERTIES PASS_REGULAR_EXPRESSION "^construct move [|] construct \n$")

add_executable(s05_deque rows/deque.cpp)
add_test(NAME s05_deque COMMAND s05_deque)
set_tests_properties(s05_deque PROPERTIES PASS_REGULAR_EXPRESSION "^3 5 2\n$")

add_executable(s05_view rows/view.cpp)
add_test(NAME s05_view COMMAND s05_view)
set_tests_properties(s05_view PROPERTIES PASS_REGULAR_EXPRESSION "^title Title *\n$")

add_executable(s05_string_ops rows/string_ops.cpp)
add_test(NAME s05_string_ops COMMAND s05_string_ops)
set_tests_properties(s05_string_ops PROPERTIES PASS_REGULAR_EXPRESSION "^1 000042 42 1\n$")

# ---- 第 2 篇：遍历与删除 ----
add_executable(s05_iterator traversal/iterator.cpp)
add_test(NAME s05_iterator COMMAND s05_iterator)
set_tests_properties(s05_iterator PROPERTIES PASS_REGULAR_EXPRESSION "^id=2 total=2\nid=4 total=6\nid=6 total=12\n$")

add_executable(s05_erase traversal/erase.cpp)
add_test(NAME s05_erase COMMAND s05_erase)
set_tests_properties(s05_erase PROPERTIES PASS_REGULAR_EXPRESSION "^2\n4\n$")

add_executable(s05_fifo traversal/fifo.cpp)
add_test(NAME s05_fifo COMMAND s05_fifo)
set_tests_properties(s05_fifo PROPERTIES PASS_REGULAR_EXPRESSION "^task=9 left=1\ntask=2 left=0\n$")

# ---- 第 3 篇：按键查找 ----
add_executable(s05_dictionary lookup/dictionary.cpp)
add_test(NAME s05_dictionary COMMAND s05_dictionary)
set_tests_properties(s05_dictionary PROPERTIES PASS_REGULAR_EXPRESSION "^1 0 2 *\n$")

add_executable(s05_entry lookup/entry.cpp)
add_test(NAME s05_entry COMMAND s05_entry)
set_tests_properties(s05_entry PROPERTIES PASS_REGULAR_EXPRESSION "^price=1 0 1 0\n$")

add_executable(s05_deduplicate lookup/deduplicate.cpp)
add_test(NAME s05_deduplicate COMMAND s05_deduplicate)
set_tests_properties(s05_deduplicate PROPERTIES PASS_REGULAR_EXPRESSION "^2 5 9 *\n$")

add_executable(s05_seen lookup/seen.cpp)
add_test(NAME s05_seen COMMAND s05_seen)
set_tests_properties(s05_seen PROPERTIES PASS_REGULAR_EXPRESSION "^10 10 0\n$")

add_executable(s05_binding lookup/binding.cpp)
add_test(NAME s05_binding COMMAND s05_binding)
set_tests_properties(s05_binding PROPERTIES PASS_REGULAR_EXPRESSION "^7 2 *\n$")

add_executable(s05_hash_key lookup/hash_key.cpp)
add_test(NAME s05_hash_key COMMAND s05_hash_key)
set_tests_properties(s05_hash_key PROPERTIES PASS_REGULAR_EXPRESSION "^1 0\n$")

# ---- 第 4 篇：筛选、排序与取前几名 ----
add_executable(s05_predicate algorithm/predicate.cpp)
add_test(NAME s05_predicate COMMAND s05_predicate)
set_tests_properties(s05_predicate PROPERTIES PASS_REGULAR_EXPRESSION "^2 *\n$")

add_executable(s05_functor_vs_lambda algorithm/functor_vs_lambda.cpp)
add_test(NAME s05_functor_vs_lambda COMMAND s05_functor_vs_lambda)
set_tests_properties(s05_functor_vs_lambda PROPERTIES PASS_REGULAR_EXPRESSION "^2 2 44\n$")

add_executable(s05_capture_this algorithm/capture_this.cpp)
add_test(NAME s05_capture_this COMMAND s05_capture_this)
set_tests_properties(s05_capture_this PROPERTIES PASS_REGULAR_EXPRESSION "^2\n$")

add_executable(s05_capture_init algorithm/capture_init.cpp)
add_test(NAME s05_capture_init COMMAND s05_capture_init)
set_tests_properties(s05_capture_init PROPERTIES PASS_REGULAR_EXPRESSION "^01 7 1\n$")

add_executable(s05_order algorithm/order.cpp)
add_test(NAME s05_order COMMAND s05_order)
set_tests_properties(s05_order PROPERTIES PASS_REGULAR_EXPRESSION "^2 7 1 *\n$")

add_executable(s05_partial algorithm/partial.cpp)
add_test(NAME s05_partial COMMAND s05_partial)
set_tests_properties(s05_partial PROPERTIES PASS_REGULAR_EXPRESSION "^1 4\n2\n$")

add_executable(s05_nth algorithm/nth.cpp)
add_test(NAME s05_nth COMMAND s05_nth)
set_tests_properties(s05_nth PROPERTIES PASS_REGULAR_EXPRESSION "^7 1\n$")

add_executable(s05_distinct algorithm/distinct.cpp)
add_test(NAME s05_distinct COMMAND s05_distinct)
set_tests_properties(s05_distinct PROPERTIES PASS_REGULAR_EXPRESSION "^size=4 kept=2\nsize=2\n2\n4\n$")

add_executable(s05_lower algorithm/lower.cpp)
add_test(NAME s05_lower COMMAND s05_lower)
set_tests_properties(s05_lower PROPERTIES PASS_REGULAR_EXPRESSION "^from=4 next=4\nfrom=5 next=6\nfrom=9 end\n$")

add_executable(s05_lower_struct algorithm/lower_struct.cpp)
add_test(NAME s05_lower_struct COMMAND s05_lower_struct)
set_tests_properties(s05_lower_struct PROPERTIES PASS_REGULAR_EXPRESSION "^4 1[.]5 1\n$")

add_executable(s05_heap algorithm/heap.cpp)
add_test(NAME s05_heap COMMAND s05_heap)
set_tests_properties(s05_heap PROPERTIES PASS_REGULAR_EXPRESSION "^9 4 *\n$")

add_executable(s05_min_queue algorithm/min_queue.cpp)
add_test(NAME s05_min_queue COMMAND s05_min_queue)
set_tests_properties(s05_min_queue PROPERTIES PASS_REGULAR_EXPRESSION "^1 2\n$")

add_executable(s05_heap_on_vector algorithm/heap_on_vector.cpp)
add_test(NAME s05_heap_on_vector COMMAND s05_heap_on_vector)
set_tests_properties(s05_heap_on_vector PROPERTIES PASS_REGULAR_EXPRESSION "^1 3\n$")

add_executable(s05_mask algorithm/mask.cpp)
add_test(NAME s05_mask COMMAND s05_mask)
set_tests_properties(s05_mask PROPERTIES PASS_REGULAR_EXPRESSION "^10 1 *\n$")

# ---- 第 5 篇：文件、目录与计时 ----
add_executable(s05_text_file files/text_file.cpp)
add_test(NAME s05_text_file COMMAND s05_text_file)
set_tests_properties(s05_text_file PROPERTIES PASS_REGULAR_EXPRESSION "^rows=3 \\[name cat\\]\n$")

add_executable(s05_binary_file files/binary_file.cpp)
add_test(NAME s05_binary_file COMMAND s05_binary_file)
set_tests_properties(s05_binary_file PROPERTIES PASS_REGULAR_EXPRESSION "^12 12 4\n$")

add_executable(s05_directory files/directory.cpp)
add_test(NAME s05_directory COMMAND s05_directory)
set_tests_properties(s05_directory PROPERTIES PASS_REGULAR_EXPRESSION "^created 1 0 0\n$")

add_executable(s05_elapsed files/elapsed.cpp)
add_test(NAME s05_elapsed COMMAND s05_elapsed)
set_tests_properties(s05_elapsed PROPERTIES PASS_REGULAR_EXPRESSION "^at least 20ms: 1\n$")
