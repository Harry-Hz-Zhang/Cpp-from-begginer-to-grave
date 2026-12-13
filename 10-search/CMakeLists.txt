# 每个测试都用 PASS_REGULAR_EXPRESSION 核对整段输出。改动了打印的文字或者中间结果，测试就会失败。
add_executable(s10_l2 01-distance/l2.cpp)
add_test(NAME s10_l2 COMMAND s10_l2)
set_tests_properties(s10_l2 PROPERTIES PASS_REGULAR_EXPRESSION
    "^第 1 维累加后是 9\n第 2 维累加后是 25\n$")
add_executable(s10_dot 01-distance/dot.cpp)
add_test(NAME s10_dot COMMAND s10_dot)
set_tests_properties(s10_dot PROPERTIES PASS_REGULAR_EXPRESSION
    "^这篇文章的内积是 10\n$")
add_executable(s10_cosine 01-distance/cosine.cpp)
add_test(NAME s10_cosine COMMAND s10_cosine)
set_tests_properties(s10_cosine PROPERTIES PASS_REGULAR_EXPRESSION
    "^余弦相似度是 0[.]8\n$")
add_executable(s10_dispatch 01-distance/dispatch.cpp)
add_test(NAME s10_dispatch COMMAND s10_dispatch)
set_tests_properties(s10_dispatch PROPERTIES PASS_REGULAR_EXPRESSION
    "^scalar 算得 55\nneon 算得 55\n$")

# 这两个示例使用 Arm 处理器的 NEON 指令，只在 64 位 Arm 机器上构建。其他处理器仍可运行本章的其余实验。
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
    add_executable(s10_neon 01-distance/neon.cpp)
    add_test(NAME s10_neon COMMAND s10_neon)
    set_tests_properties(s10_neon PROPERTIES PASS_REGULAR_EXPRESSION
        "^逐项算得 14，分组算得 14\n$")

    add_executable(s10_neon_loop 01-distance/neon_loop.cpp)
    add_test(NAME s10_neon_loop COMMAND s10_neon_loop)
    set_tests_properties(s10_neon_loop PROPERTIES PASS_REGULAR_EXPRESSION
        "^逐个累加 1[.]90000033，四个一组 1[.]9000001\n两个结果不完全相同，相差 2[.]38418579e-07\n$")
endif()

add_executable(s10_flat 02-ranking/flat.cpp)
add_test(NAME s10_flat COMMAND s10_flat)
set_tests_properties(s10_flat PROPERTIES PASS_REGULAR_EXPRESSION
    "^最近的是第 2 号行，坐标是 3\n$")
add_executable(s10_top_k 02-ranking/top_k.cpp)
add_test(NAME s10_top_k COMMAND s10_top_k)
set_tests_properties(s10_top_k PROPERTIES PASS_REGULAR_EXPRESSION
    "^淘汰第 0 号行\n淘汰第 3 号行\n第一名和第二名的行号是 2 和 1\n$")
add_executable(s10_filter 02-ranking/filter.cpp)
add_test(NAME s10_filter COMMAND s10_filter)
set_tests_properties(s10_filter PROPERTIES PASS_REGULAR_EXPRESSION
    "^第 2 号行可以参与打分。\n$")
add_executable(s10_buckets 02-ranking/buckets.cpp)
add_test(NAME s10_buckets COMMAND s10_buckets)
set_tests_properties(s10_buckets PROPERTIES PASS_REGULAR_EXPRESSION
    "^查了 1 组，最近点是 1\n查了 2 组，最近点是 6\n$")

add_executable(s10_greedy 03-graph/greedy.cpp)
add_test(NAME s10_greedy COMMAND s10_greedy)
set_tests_properties(s10_greedy PROPERTIES PASS_REGULAR_EXPRESSION
    "^停在第 1 号点，距离是 3\n$")
add_executable(s10_frontier 03-graph/frontier.cpp)
add_test(NAME s10_frontier COMMAND s10_frontier)
set_tests_properties(s10_frontier PROPERTIES PASS_REGULAR_EXPRESSION
    "^访问第 0 号点\n访问第 1 号点\n访问第 2 号点\n访问第 3 号点\n访问第 4 号点\n$")
add_executable(s10_layers 03-graph/layers.cpp)
add_test(NAME s10_layers COMMAND s10_layers)
set_tests_properties(s10_layers PROPERTIES PASS_REGULAR_EXPRESSION
    "^上层选中 3，下层找到 4\n$")
add_executable(s10_level 03-graph/level.cpp)
add_test(NAME s10_level COMMAND s10_level)
set_tests_properties(s10_level PROPERTIES PASS_REGULAR_EXPRESSION
    "^最高层是第 0 层的点有 753 个\n最高层是第 1 层的点有 180 个\n最高层是第 2 层的点有 51 个\n最高层是第 3 层的点有 14 个\n最高层是第 5 层的点有 2 个\n$")
add_executable(s10_bounded 03-graph/bounded.cpp)
add_test(NAME s10_bounded COMMAND s10_bounded)
set_tests_properties(s10_bounded PROPERTIES PASS_REGULAR_EXPRESSION
    "^ef=1\n  展开第 0 号点\n  展开第 1 号点\n  最近的是第 1 号点，距离 3\nef=2\n  展开第 0 号点\n  展开第 1 号点\n  展开第 2 号点\n  展开第 3 号点\n  展开第 4 号点\n  最近的是第 4 号点，距离 0\n$")
add_executable(s10_prune 03-graph/prune.cpp)
add_test(NAME s10_prune COMMAND s10_prune)
set_tests_properties(s10_prune PROPERTIES PASS_REGULAR_EXPRESSION
    "^只按远近取两个：坐标 1 和 2\n按裁剪规则取两个：坐标 1 和 -3\n$")
add_executable(s10_insert 03-graph/insert.cpp)
add_test(NAME s10_insert COMMAND s10_insert)
set_tests_properties(s10_insert PROPERTIES PASS_REGULAR_EXPRESSION
    "^插入 0、10、-10 之后：入口是坐标 0\n  第 1 层\n  第 0 层  0: 10 -10  10: 0  -10: 0\n插入 5 之后：入口是坐标 5\n  第 1 层\n  第 0 层  0: 10 -10 5  10: 0 5  -10: 0  5: 0 10\n插入 -5、2 之后：入口是坐标 5\n  第 1 层\n  第 0 层  0: 2 -5  10: 0 5  -10: 0 -5  5: 0 10 2  -5: 0 -10  2: 0 5\n插入 7、3 之后：入口是坐标 5\n  第 1 层  5: 7  7: 5\n  第 0 层  0: 2 -5  10: 0 5 7  -10: 0 -5  5: 7 3  -5: 0 -10  2: 0 5 3  7: 5 10  3: 2 5\n查询坐标 4：最近的两个点是坐标 5 和 3\n$")

add_executable(s10_int8 04-quantization/int8.cpp)
add_test(NAME s10_int8 COMMAND s10_int8)
set_tests_properties(s10_int8 PROPERTIES PASS_REGULAR_EXPRESSION
    "^整数编码是 -23，还原值是 -2[.]3\n$")
add_executable(s10_rerank 04-quantization/rerank.cpp)
add_test(NAME s10_rerank COMMAND s10_rerank)
set_tests_properties(s10_rerank PROPERTIES PASS_REGULAR_EXPRESSION
    "^第 0 号行的粗略距离是 0\n第 1 号行的粗略距离是 0\n重排后第一名是第 1 号行。\n$")

add_executable(s10_overlap 05-sparse/overlap.cpp)
add_test(NAME s10_overlap COMMAND s10_overlap)
set_tests_properties(s10_overlap PROPERTIES PASS_REGULAR_EXPRESSION
    "^只有位置 4 重合，内积是 15\n$")
add_executable(s10_inverted 05-sparse/inverted.cpp)
add_test(NAME s10_inverted COMMAND s10_inverted)
set_tests_properties(s10_inverted PROPERTIES PASS_REGULAR_EXPRESSION
    "^第 0 号行得 6 分。\n第 1 号行得 1 分。\n第 2 号行得 6 分。\n$")

add_executable(s10_rrf 06-fusion/rrf.cpp)
add_test(NAME s10_rrf COMMAND s10_rrf)
set_tests_properties(s10_rrf PROPERTIES PASS_REGULAR_EXPRESSION
    "^合并后的第一名是 B，得分为 0[.]0322581\n$")
add_executable(s10_maxsim 06-fusion/maxsim.cpp)
add_test(NAME s10_maxsim COMMAND s10_maxsim)
set_tests_properties(s10_maxsim PROPERTIES PASS_REGULAR_EXPRESSION
    "^文档总分是 9\n$")
add_executable(s10_recall 06-fusion/recall.cpp)
add_test(NAME s10_recall COMMAND s10_recall)
set_tests_properties(s10_recall PROPERTIES PASS_REGULAR_EXPRESSION
    "^前五名的召回率是 80%\n$")

# 给本章全部测试加上 10 秒超时，练习时写出死循环也能及时得到失败报告。
get_property(s10_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${s10_tests} PROPERTIES TIMEOUT 10)
