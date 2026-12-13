// 这个实现文件属于同一个模块，能看到主接口里的声明。
module lesson.geometry;
import :detail; // 导入本模块的内部分区，拿到 squared。

int length_squared(Point p) {
    return squared(p.x) + squared(p.y);
}
