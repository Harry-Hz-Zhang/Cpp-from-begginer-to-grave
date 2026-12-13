// 内部分区：没有写 export，只有 lesson.geometry 这个模块自己的文件能导入它。
module lesson.geometry:detail;

int squared(int value) {
    return value * value;
}
