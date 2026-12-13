cmake_minimum_required(VERSION 4.4)

# 点号在正则里有特殊含义，写成 [.] 就只匹配一个点。
set(files main.cpp distance.cpp)
list(APPEND files test.cpp)
list(FILTER files EXCLUDE REGEX "^test[.]cpp$")
list(LENGTH files size)
message(STATUS "还剩 ${size} 个文件")
foreach(file IN LISTS files)
    message(STATUS "编译 ${file}")
endforeach()
