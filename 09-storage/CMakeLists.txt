add_executable(s09_columns layout/columns.cpp)
add_test(NAME s09_columns COMMAND s09_columns)
set_tests_properties(s09_columns PROPERTIES PASS_REGULAR_EXPRESSION "^id=6 kept=3 *\n$")

add_executable(s09_row_id layout/row_id.cpp)
add_test(NAME s09_row_id COMMAND s09_row_id)
set_tests_properties(s09_row_id PROPERTIES PASS_REGULAR_EXPRESSION "^segment=2 offset=9 *\n$")

add_executable(s09_pin buffer/pin.cpp)
add_test(NAME s09_pin COMMAND s09_pin)
set_tests_properties(s09_pin PROPERTIES PASS_REGULAR_EXPRESSION "^users=1 2 1 0 *\n$")

add_executable(s09_text files/text.cpp)
add_test(NAME s09_text COMMAND s09_text)
set_tests_properties(s09_text PROPERTIES PASS_REGULAR_EXPRESSION "^row=6 score=5 *\n$")

add_executable(s09_file files/file.cpp)
add_test(NAME s09_file COMMAND s09_file)
set_tests_properties(s09_file PROPERTIES PASS_REGULAR_EXPRESSION "^second=6 *\n$")

add_executable(s09_encode binary/encode.cpp)
add_test(NAME s09_encode COMMAND s09_encode)
set_tests_properties(s09_encode PROPERTIES PASS_REGULAR_EXPRESSION "^low=44 high=1 *\n$")

add_executable(s09_decode binary/decode.cpp)
add_test(NAME s09_decode COMMAND s09_decode)
set_tests_properties(s09_decode PROPERTIES PASS_REGULAR_EXPRESSION "^rows=300 6 bytes=4 *\n$")

add_executable(s09_transaction txn/transaction.cpp)
add_test(NAME s09_transaction COMMAND s09_transaction)
set_tests_properties(s09_transaction PROPERTIES PASS_REGULAR_EXPRESSION "^draft=6 rolled_back=4 committed=6 *\n$")

add_executable(s09_visibility txn/visibility.cpp)
add_test(NAME s09_visibility COMMAND s09_visibility)
set_tests_properties(s09_visibility PROPERTIES PASS_REGULAR_EXPRESSION "^at10=1 at12=0 *\n$")

add_executable(s09_versions txn/versions.cpp)
add_test(NAME s09_versions COMMAND s09_versions)
set_tests_properties(s09_versions PROPERTIES PASS_REGULAR_EXPRESSION "^at10=4\nat12=6\nat15=6\n$")

add_executable(s09_wal recovery/wal.cpp)
add_test(NAME s09_wal COMMAND s09_wal)
set_tests_properties(s09_wal PROPERTIES PASS_REGULAR_EXPRESSION "^log=6 page=4 *\n$")

add_executable(s09_checkpoint recovery/checkpoint.cpp)
add_test(NAME s09_checkpoint COMMAND s09_checkpoint)
set_tests_properties(s09_checkpoint PROPERTIES PASS_REGULAR_EXPRESSION "^page=6 through=2 *\n$")

add_executable(s09_replay recovery/replay.cpp)
add_test(NAME s09_replay COMMAND s09_replay)
set_tests_properties(s09_replay PROPERTIES PASS_REGULAR_EXPRESSION "^replayed=1 value=9 *\n$")

add_executable(s09_log_file recovery/log_file.cpp)
add_test(NAME s09_log_file COMMAND s09_log_file)
set_tests_properties(s09_log_file PROPERTIES PASS_REGULAR_EXPRESSION "^apply=3 value=9\n$")

# 以下是修订时新增的示例。写文件的示例只写系统临时目录，结束前自己清理。
add_executable(s09_raw_file binary/raw_file.cpp)
add_test(NAME s09_raw_file COMMAND s09_raw_file)
set_tests_properties(s09_raw_file PROPERTIES PASS_REGULAR_EXPRESSION
    "^bytes: 2c 01 00 00 00 00 c0 3f 00 00 00 c0\nid=300 values=1[.]5 -2\n$")

add_executable(s09_evict buffer/evict.cpp)
add_test(NAME s09_evict COMMAND s09_evict)
set_tests_properties(s09_evict PROPERTIES PASS_REGULAR_EXPRESSION "^evict 2 to load 3\nevict 1 to load 4\npool: 4 3\n$")

add_executable(s09_snapshot_read txn/snapshot_read.cpp)
add_test(NAME s09_snapshot_read COMMAND s09_snapshot_read)
set_tests_properties(s09_snapshot_read PROPERTIES PASS_REGULAR_EXPRESSION
    "^uncommitted: early=4 new=4\ncommitted: early=4 late=6\n$")

add_executable(s09_record recovery/record.cpp)
add_test(NAME s09_record COMMAND s09_record)
set_tests_properties(s09_record PROPERTIES PASS_REGULAR_EXPRESSION
    "^size=17\nbytes: 01 00 00 00 02 00 00 00 00 00 00 00 06 00 00 00 06\n$")

add_executable(s09_torn recovery/torn.cpp)
add_test(NAME s09_torn COMMAND s09_torn)
set_tests_properties(s09_torn PROPERTIES PASS_REGULAR_EXPRESSION
    "^complete: size=51 replayed=3 score=9 dropped=0 stopped=end\ncut: size=50 replayed=2 score=6 dropped=16 stopped=short payload\ncut: size=40 replayed=2 score=6 dropped=6 stopped=short header\ncut: size=34 replayed=2 score=6 dropped=0 stopped=end\nflipped: size=51 replayed=1 score=4 dropped=34 stopped=bad checksum\n$")

add_executable(s09_recover recovery/recover.cpp)
add_test(NAME s09_recover COMMAND s09_recover)
set_tests_properties(s09_recover PROPERTIES PASS_REGULAR_EXPRESSION
    "^restart: size=44 replayed=2 score=6\ntruncated: size=34\nappended: size=51 replayed=3 score=9\n$")

# 下面两个示例用到 fsync、fcntl 这类 POSIX 系统调用，macOS 和 Linux 都有，Windows 上没有。
if(UNIX)
    add_executable(s09_durable recovery/durable.cpp)
    add_test(NAME s09_durable COMMAND s09_durable)
    set_tests_properties(s09_durable PROPERTIES PASS_REGULAR_EXPRESSION
        "^after fwrite: file has 0 bytes\nafter fflush: file has 17 bytes\nafter sync: file has 17 bytes, synced=1\n$")

    add_executable(s09_rename recovery/rename.cpp)
    add_test(NAME s09_rename COMMAND s09_rename)
    set_tests_properties(s09_rename PROPERTIES PASS_REGULAR_EXPRESSION
        "^before rename: value=4 through=1\nafter rename: value=6 through=2\ntmp_exists=0 dir_synced=1\n$")
endif()

# 给本章全部测试加上 10 秒超时。练习时不小心写出死循环，测试会报告超时而不是一直等下去。
get_property(s09_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${s09_tests} PROPERTIES TIMEOUT 10)
