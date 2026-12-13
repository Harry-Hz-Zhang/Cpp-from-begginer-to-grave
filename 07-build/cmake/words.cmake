cmake_minimum_required(VERSION 4.4)

# 同一个列表带着引号传入时，只有一个参数。
set(names "red apple" pear)
message(STATUS "内容是 ${names}")
function(count_words)
    message(STATUS "收到 ${ARGC} 个参数")
endfunction()
count_words("${names}")
count_words(${names})
