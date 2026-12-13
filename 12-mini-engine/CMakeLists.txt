# 把表和距离计算编成一个静态库。三个程序共用这份实现。
add_library(s12_engine STATIC src/table.cpp src/distance.cpp)
target_include_directories(s12_engine PUBLIC include)

add_executable(s12_demo app/main.cpp)
target_link_libraries(s12_demo PRIVATE s12_engine)
add_test(NAME s12_demo COMMAND s12_demo)
set_tests_properties(s12_demo PROPERTIES PASS_REGULAR_EXPRESSION
    "^c1=6 distance_squared=0[.]06 *\nc1=4 distance_squared=0[.]10 *\n$")

add_executable(s12_filter_test tests/filter_test.cpp)
target_link_libraries(s12_filter_test PRIVATE s12_engine)
add_test(NAME s12_filter_test COMMAND s12_filter_test)

add_executable(s12_rank_test tests/rank_test.cpp)
target_link_libraries(s12_rank_test PRIVATE s12_engine)
add_test(NAME s12_rank_test COMMAND s12_rank_test)
set_tests_properties(s12_filter_test s12_rank_test PROPERTIES TIMEOUT 10)
set_tests_properties(s12_demo PROPERTIES TIMEOUT 10)

# ---------- 第 2 步：按列存放，用容量为 k 的堆取前几名 ----------
add_library(s12_step2 STATIC step2-columns/table.cpp)
add_executable(s12_step2_demo step2-columns/main.cpp)
target_link_libraries(s12_step2_demo PRIVATE s12_step2)
add_test(NAME s12_step2_demo COMMAND s12_step2_demo)
set_tests_properties(s12_step2_demo PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
    "^c1=6 distance_squared=0[.]06\nc1=4 distance_squared=0[.]10\n$")
add_executable(s12_step2_test step2-columns/test.cpp)
target_link_libraries(s12_step2_test PRIVATE s12_step2)
add_test(NAME s12_step2_test COMMAND s12_step2_test)
set_tests_properties(s12_step2_test PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
    "^filtered=1 none=1 ordered=1 limited=1 zero=1\n$")

# ---------- 第 3 步：主键、删除位图、更新等于新行加删除标记 ----------
add_library(s12_step3 STATIC step3-delete/table.cpp)
add_executable(s12_step3_demo step3-delete/main.cpp)
target_link_libraries(s12_step3_demo PRIVATE s12_step3)
add_test(NAME s12_step3_demo COMMAND s12_step3_demo)
set_tests_properties(s12_step3_demo PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
    "^before: rows=5 live=5\nc1=5 distance_squared=0[.]00\nc1=4 distance_squared=0[.]10\nafter: rows=6 live=4\nc1=6 distance_squared=0[.]06\nc1=4 distance_squared=0[.]10\n$")
add_executable(s12_step3_test step3-delete/test.cpp)
target_link_libraries(s12_step3_test PRIVATE s12_step3)
add_test(NAME s12_step3_test COMMAND s12_step3_test)
set_tests_properties(s12_step3_test PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
    "^unique=1 updated=1 erased=1 skipped=1 wide=1\n$")

# 第 4 步和第 5 步要调用 fsync、fcntl 这类 POSIX 系统调用，macOS 和 Linux 都有，Windows 上没有。
if(UNIX)
    # ---------- 第 4 步：每次写入先追加日志并同步，启动时重放 ----------
    # 这个库在第 3 步的表外面加了一层，所以要链接第 3 步的库。PUBLIC 让用它的程序也能用到那张表。
    add_library(s12_step4 STATIC step4-wal/log.cpp step4-wal/store.cpp)
    target_link_libraries(s12_step4 PUBLIC s12_step3)
    add_executable(s12_step4_demo step4-wal/main.cpp)
    target_link_libraries(s12_step4_demo PRIVATE s12_step4)
    add_test(NAME s12_step4_demo COMMAND s12_step4_demo)
    set_tests_properties(s12_step4_demo PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
        "^log bytes=164\nreplayed=4 dropped=0 live=4\nc1=6 distance_squared=0[.]06\nc1=4 distance_squared=0[.]10\nreplayed=4 dropped=10 live=4\nc1=6 distance_squared=0[.]06\nc1=4 distance_squared=0[.]10\n$")
    add_executable(s12_step4_test step4-wal/test.cpp)
    target_link_libraries(s12_step4_test PRIVATE s12_step4)
    add_test(NAME s12_step4_test COMMAND s12_step4_test)
    set_tests_properties(s12_step4_test PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
        "^replayed=1 damaged=1 appended=1 reopened=1\n$")

    # ---------- 第 5 步：一把写锁加一个原子的已发布行数 ----------
    find_package(Threads REQUIRED)
    add_library(s12_step5 STATIC step5-concurrent/engine.cpp step4-wal/log.cpp)
    target_link_libraries(s12_step5 PUBLIC Threads::Threads)
    add_executable(s12_step5_demo step5-concurrent/main.cpp)
    target_link_libraries(s12_step5_demo PRIVATE s12_step5)
    add_test(NAME s12_step5_demo COMMAND s12_step5_demo)
    set_tests_properties(s12_step5_demo PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION
        "^published=4\nc1=6 distance_squared=0[.]06\nc1=4 distance_squared=0[.]10\n$")
    # 这个测试让一个写线程和两个读线程同时运行。每次写入都要同步一次磁盘，所以超时放宽到 30 秒。
    add_executable(s12_step5_test step5-concurrent/test.cpp)
    target_link_libraries(s12_step5_test PRIVATE s12_step5)
    add_test(NAME s12_step5_test COMMAND s12_step5_test)
    set_tests_properties(s12_step5_test PROPERTIES TIMEOUT 30 PASS_REGULAR_EXPRESSION
        "^published=204 broken=0\nc1=6 distance_squared=0[.]06\nc1=4 distance_squared=0[.]10\n$")
endif()
