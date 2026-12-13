# 库没有 main。它把 area.cpp 编译以后归档成 libshape.a。
add_library(shape STATIC area.cpp)

# 头文件不在 src 里，所以用工程根目录来定位。
# PUBLIC 表示库自己编译时要用这条路径，链接这个库的目标也会得到它。
target_include_directories(shape PUBLIC "${PROJECT_SOURCE_DIR}/include")
