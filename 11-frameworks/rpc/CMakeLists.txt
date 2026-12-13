# 三个库都是事先装在本机的（例如 brew install abseil protobuf grpc）。
# CONFIG 表示只找库自己带来的包配置文件，REQUIRED 表示找不到就中止配置。
find_package(absl CONFIG REQUIRED)
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

# 找到包以后，可以链接它提供的目标。带两个冒号的名字一定是目标。
add_executable(s11_status status.cpp)
target_link_libraries(s11_status PRIVATE absl::statusor)
add_test(NAME s11_status COMMAND s11_status)
set_tests_properties(s11_status PROPERTIES PASS_REGULAR_EXPRESSION "^7 NOT_FOUND *\n$")

# 把协议文件翻译成消息类和服务接口。生成文件留在构建目录里。
add_library(s11_proto STATIC lookup.proto)
# 第一次生成消息类：lookup.pb.h 和 lookup.pb.cc。
protobuf_generate(TARGET s11_proto LANGUAGE cpp APPEND_PATH)
# 第二次借助 gRPC 插件生成客户端代理和服务基类：lookup.grpc.pb.h 和 lookup.grpc.pb.cc。
protobuf_generate(TARGET s11_proto LANGUAGE grpc APPEND_PATH
    GENERATE_EXTENSIONS .grpc.pb.h .grpc.pb.cc
    PLUGIN "protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>")
# 生成的头文件在构建目录里。PUBLIC 让链接 s11_proto 的程序也能包含它们。
target_include_directories(s11_proto PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(s11_proto PUBLIC protobuf::libprotobuf gRPC::grpc++)

add_executable(s11_message message.cpp)
target_link_libraries(s11_message PRIVATE s11_proto)
add_test(NAME s11_message COMMAND s11_message)
set_tests_properties(s11_message PROPERTIES PASS_REGULAR_EXPRESSION "^decoded=1 id=7 count=3 *\n$")

add_executable(s11_rpc call.cpp service.cpp)
target_link_libraries(s11_rpc PRIVATE s11_proto)
add_test(NAME s11_rpc COMMAND s11_rpc)
# 这项测试只看退出码。万一服务没有正常关闭，15 秒后判为失败，不会一直等下去。
set_tests_properties(s11_rpc PROPERTIES TIMEOUT 15)
