# 查询和计时练习只需要 C++ 标准库。
add_executable(s11_parse query/parse.cpp)
add_test(NAME s11_parse COMMAND s11_parse)
set_tests_properties(s11_parse PROPERTIES PASS_REGULAR_EXPRESSION "^c1 < 7 *\n$")

add_executable(s11_operator query/operator.cpp)
add_test(NAME s11_operator COMMAND s11_operator)
set_tests_properties(s11_operator PROPERTIES PASS_REGULAR_EXPRESSION "^2 4 6 *\n$")

add_executable(s11_lazy query/lazy.cpp)
add_test(NAME s11_lazy COMMAND s11_lazy)
set_tests_properties(s11_lazy PROPERTIES PASS_REGULAR_EXPRESSION "^10 20 30 reads=3 *\n$")

add_executable(s11_filter_text query/filter_text.cpp)
add_test(NAME s11_filter_text COMMAND s11_filter_text)
set_tests_properties(s11_filter_text PROPERTIES PASS_REGULAR_EXPRESSION "^c1 < 7 removed=1\n2\n4\n6\n$")

add_executable(s11_clock timing/clock.cpp)
add_test(NAME s11_clock COMMAND s11_clock)
set_tests_properties(s11_clock PROPERTIES PASS_REGULAR_EXPRESSION "^total=14 ns=[0-9]+ *\n$")

# 远程调用练习默认关闭。它要求本机已经用 Homebrew 安装 abseil、protobuf 和 grpc。
option(LEARN_RPC "Use installed Abseil, Protobuf and gRPC packages" OFF)
if(LEARN_RPC)
    add_subdirectory(rpc)
endif()

# 测试框架、基准测试和日志三个第三方库的练习，默认关闭。
# 打开以后，配置阶段需要取得三份源码：要么联网下载，要么用本机已有的目录代替下载。
option(LEARN_QUALITY "Build the GoogleTest, Google Benchmark and spdlog examples" OFF)

# 可选的离线捷径：一个已经放着 googletest-src、benchmark-src、spdlog-src 的本地目录。
# 给了这个路径就等于同时打开上面的开关，并且三份源码都从这里读取，不发起下载。
set(LESSON_DEPS "" CACHE PATH "Optional local directory holding googletest-src, benchmark-src and spdlog-src")
if(LEARN_QUALITY OR LESSON_DEPS)
    add_subdirectory(quality)
endif()
