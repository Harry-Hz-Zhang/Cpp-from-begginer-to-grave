cmake_minimum_required(VERSION 4.4)
project(Cpp-from-begginer-to-grave)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 保留创建工程时的示例。后面的每个小程序都有自己的入口。
add_executable(Cpp-from-begginer-to-grave main.cpp)

enable_testing()
add_subdirectory(01-clion)
add_subdirectory(02-syntax)
add_subdirectory(03-memory)
add_subdirectory(04-classes)
add_subdirectory(05-standard)
add_subdirectory(06-generic)
add_subdirectory(07-build)
add_subdirectory(08-concurrency)
add_subdirectory(09-storage)
add_subdirectory(10-search)
add_subdirectory(11-frameworks)
add_subdirectory(12-mini-engine)
