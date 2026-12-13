// 这个头文件回答：函数体写进头文件以后，怎样才不会在链接时重复？
#pragma once

// inline 告诉链接器：各个源文件里的这份定义是同一个东西，留一份就行。
// 实验时把 inline 这个词删掉再构建，就能看到「重复定义」的链接错误。
inline int twice(int x) {
    return x * 2;
}
