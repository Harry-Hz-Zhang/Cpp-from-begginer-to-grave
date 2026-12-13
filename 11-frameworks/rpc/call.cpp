#include "service.h"
#include <grpcpp/grpcpp.h>
#include <iostream>

int main() {
    // 服务和客户端在同一进程里通信，不占用网络端口。
    Counter service;
    grpc::ServerBuilder builder;
    builder.RegisterService(&service);
    auto server = builder.BuildAndStart();
    auto channel = server->InProcessChannel(grpc::ChannelArguments{});
    auto client = lesson::Vectors::NewStub(channel);

    lesson::Request request;
    request.add_coordinates(3);
    request.add_coordinates(4);
    lesson::Reply reply;
    grpc::ClientContext context;
    auto status = client->Count(&context, request, &reply);
    std::cout << "dimensions=" << reply.dimensions() << '\n';
    server->Shutdown();
    return status.ok() && reply.dimensions() == 2 ? 0 : 1;
}
