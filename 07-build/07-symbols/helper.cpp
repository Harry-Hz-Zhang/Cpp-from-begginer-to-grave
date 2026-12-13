// 第一个包含 twice.h 的源文件。编译它时，twice 的函数体被贴进来一份。
#include "twice.h"

int helper() {
    return twice(1);
}
