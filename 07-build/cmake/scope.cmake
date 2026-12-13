cmake_minimum_required(VERSION 4.4)

# 函数可以读外面的值，直接 set 只改自己的那一份。
set(rows 4)
function(take_two)
    message(STATUS "原来有 ${rows} 行")
    set(rows 2)
    set(picked "${rows}" PARENT_SCOPE)
endfunction()
take_two()
message(STATUS "总共 ${rows} 行，选出 ${picked} 行")
