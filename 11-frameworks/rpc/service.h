#pragma once
#include "lookup.grpc.pb.h"

// 继承协议生成的基类，只实现这次需要的操作。
class Counter final : public lesson::Vectors::Service {
public:
    grpc::Status Count(grpc::ServerContext*, const lesson::Request* request,
                       lesson::Reply* reply) override;
};
