find_package(Threads REQUIRED)

add_executable(s08_join threads/join.cpp)
target_link_libraries(s08_join PRIVATE Threads::Threads)
add_test(NAME s08_join COMMAND s08_join)
set_tests_properties(s08_join PROPERTIES PASS_REGULAR_EXPRESSION "^sum=10 *\n$")

add_executable(s08_local threads/local.cpp)
target_link_libraries(s08_local PRIVATE Threads::Threads)
add_test(NAME s08_local COMMAND s08_local)
set_tests_properties(s08_local PROPERTIES PASS_REGULAR_EXPRESSION "^visits=2 1 *\n$")

add_executable(s08_mutex locks/mutex.cpp)
target_link_libraries(s08_mutex PRIVATE Threads::Threads)
add_test(NAME s08_mutex COMMAND s08_mutex)
set_tests_properties(s08_mutex PROPERTIES PASS_REGULAR_EXPRESSION "^rows=5 *\n$")

add_executable(s08_readers locks/readers.cpp)
target_link_libraries(s08_readers PRIVATE Threads::Threads)
add_test(NAME s08_readers COMMAND s08_readers)
set_tests_properties(s08_readers PROPERTIES PASS_REGULAR_EXPRESSION "^total=12 *\n$")

add_executable(s08_snapshot locks/snapshot.cpp)
target_link_libraries(s08_snapshot PRIVATE Threads::Threads)
add_test(NAME s08_snapshot COMMAND s08_snapshot)
set_tests_properties(s08_snapshot PROPERTIES PASS_REGULAR_EXPRESSION "^old=4 new=6 *\n$")

add_executable(s08_counter atomic/counter.cpp)
target_link_libraries(s08_counter PRIVATE Threads::Threads)
add_test(NAME s08_counter COMMAND s08_counter)
set_tests_properties(s08_counter PROPERTIES PASS_REGULAR_EXPRESSION "^rows=5 *\n$")

add_executable(s08_publish atomic/publish.cpp)
target_link_libraries(s08_publish PRIVATE Threads::Threads)
add_test(NAME s08_publish COMMAND s08_publish)
set_tests_properties(s08_publish PROPERTIES PASS_REGULAR_EXPRESSION "^row=6 *\n$")

add_executable(s08_queue tasks/queue.cpp)
target_link_libraries(s08_queue PRIVATE Threads::Threads)
add_test(NAME s08_queue COMMAND s08_queue)
set_tests_properties(s08_queue PROPERTIES PASS_REGULAR_EXPRESSION "^task=6 *\n$")

add_executable(s08_drain tasks/drain.cpp)
target_link_libraries(s08_drain PRIVATE Threads::Threads)
add_test(NAME s08_drain COMMAND s08_drain)
set_tests_properties(s08_drain PROPERTIES PASS_REGULAR_EXPRESSION "^task=6\ntask=9\nstopped\n$")

add_executable(s08_future tasks/future.cpp)
target_link_libraries(s08_future PRIVATE Threads::Threads)
add_test(NAME s08_future COMMAND s08_future)
set_tests_properties(s08_future PROPERTIES PASS_REGULAR_EXPRESSION "^squared=25 *\n$")

add_executable(s08_schedule tasks/schedule.cpp)
target_link_libraries(s08_schedule PRIVATE Threads::Threads)
add_test(NAME s08_schedule COMMAND s08_schedule)
set_tests_properties(s08_schedule PROPERTIES PASS_REGULAR_EXPRESSION "^squares: 1 4 9 16 *\n$")

add_executable(s08_merge tasks/merge.cpp)
target_link_libraries(s08_merge PRIVATE Threads::Threads)
add_test(NAME s08_merge COMMAND s08_merge)
set_tests_properties(s08_merge PROPERTIES PASS_REGULAR_EXPRESSION "^nearest=2 *\n$")

# ---------- 以下是修订时新增的示例 ----------
add_executable(s08_jthread threads/jthread.cpp)
target_link_libraries(s08_jthread PRIVATE Threads::Threads)
add_test(NAME s08_jthread COMMAND s08_jthread)
set_tests_properties(s08_jthread PROPERTIES PASS_REGULAR_EXPRESSION "^sum=10\n$")

add_executable(s08_capture threads/capture.cpp)
target_link_libraries(s08_capture PRIVATE Threads::Threads)
add_test(NAME s08_capture COMMAND s08_capture)
set_tests_properties(s08_capture PROPERTIES PASS_REGULAR_EXPRESSION "^total=7\n$")

add_executable(s08_transfer locks/transfer.cpp)
target_link_libraries(s08_transfer PRIVATE Threads::Threads)
add_test(NAME s08_transfer COMMAND s08_transfer)
set_tests_properties(s08_transfer PROPERTIES PASS_REGULAR_EXPRESSION "^a=10 b=10\n$")

add_executable(s08_rw locks/rw.cpp)
target_link_libraries(s08_rw PRIVATE Threads::Threads)
add_test(NAME s08_rw COMMAND s08_rw)
set_tests_properties(s08_rw PROPERTIES PASS_REGULAR_EXPRESSION "^rows=20000 broken=0\n$")

add_executable(s08_swap locks/swap.cpp)
target_link_libraries(s08_swap PRIVATE Threads::Threads)
add_test(NAME s08_swap COMMAND s08_swap)
set_tests_properties(s08_swap PROPERTIES PASS_REGULAR_EXPRESSION "^version=1000 broken=0\n$")

add_executable(s08_once atomic/once.cpp)
target_link_libraries(s08_once PRIVATE Threads::Threads)
add_test(NAME s08_once COMMAND s08_once)
set_tests_properties(s08_once PROPERTIES PASS_REGULAR_EXPRESSION "^winners=1 running=1\n$")

add_executable(s08_published atomic/published.cpp)
target_link_libraries(s08_published PRIVATE Threads::Threads)
add_test(NAME s08_published COMMAND s08_published)
set_tests_properties(s08_published PROPERTIES PASS_REGULAR_EXPRESSION "^published=3 sum=60\n$")

# 这个程序没有未定义行为，但第一个数每次运行都不同，所以只登记可执行文件，不登记测试。
add_executable(s08_split atomic/split.cpp)
target_link_libraries(s08_split PRIVATE Threads::Threads)

add_executable(s08_wakeup tasks/wakeup.cpp)
target_link_libraries(s08_wakeup PRIVATE Threads::Threads)
add_test(NAME s08_wakeup COMMAND s08_wakeup)
set_tests_properties(s08_wakeup PROPERTIES PASS_REGULAR_EXPRESSION "^no predicate: timeout\nwith predicate: task=6\n$")

add_executable(s08_promise tasks/promise.cpp)
target_link_libraries(s08_promise PRIVATE Threads::Threads)
add_test(NAME s08_promise COMMAND s08_promise)
set_tests_properties(s08_promise PROPERTIES PASS_REGULAR_EXPRESSION "^squared=25\n$")

add_executable(s08_pool tasks/pool.cpp)
target_link_libraries(s08_pool PRIVATE Threads::Threads)
add_test(NAME s08_pool COMMAND s08_pool)
set_tests_properties(s08_pool PROPERTIES PASS_REGULAR_EXPRESSION "^sum=30\n$")

# 给本章全部测试加上 10 秒超时。并发程序写错时常见的表现是卡住不动，超时能让测试及时报告失败。
get_property(s08_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${s08_tests} PROPERTIES TIMEOUT 10)

# 下面的程序是故意写错的，用来观察并发错误的现象。它们有三点与上面不同：
# 一、EXCLUDE_FROM_ALL 让它们不参加默认构建，只有点名构建时才会编译。
# 二、它们不登记测试，因为运行结果本来就是出错、被终止或者卡住。
# 三、名字以 _tsan 结尾的目标加了 -fsanitize=thread，让线程检查器指出是哪一行出了数据竞争。
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_executable(s08_bad_race EXCLUDE_FROM_ALL errors/race.cpp)
    target_link_libraries(s08_bad_race PRIVATE Threads::Threads)

    add_executable(s08_bad_race_tsan EXCLUDE_FROM_ALL errors/race.cpp)
    target_compile_options(s08_bad_race_tsan PRIVATE -g -fsanitize=thread)
    target_link_options(s08_bad_race_tsan PRIVATE -fsanitize=thread)
    target_link_libraries(s08_bad_race_tsan PRIVATE Threads::Threads)

    add_executable(s08_bad_forget EXCLUDE_FROM_ALL errors/forget.cpp)
    target_link_libraries(s08_bad_forget PRIVATE Threads::Threads)

    add_executable(s08_bad_deadlock EXCLUDE_FROM_ALL errors/deadlock.cpp)
    target_compile_options(s08_bad_deadlock PRIVATE -g)
    target_link_libraries(s08_bad_deadlock PRIVATE Threads::Threads)

    # 这一个用地址检查器。后一个参数让它连「函数返回后还在用它的局部变量」也能查出来。
    add_executable(s08_bad_dangling_capture EXCLUDE_FROM_ALL errors/dangling_capture.cpp)
    target_compile_options(s08_bad_dangling_capture PRIVATE -g -fsanitize=address -fsanitize-address-use-after-return=always -fno-omit-frame-pointer)
    target_link_options(s08_bad_dangling_capture PRIVATE -fsanitize=address)
    target_link_libraries(s08_bad_dangling_capture PRIVATE Threads::Threads)
endif()
