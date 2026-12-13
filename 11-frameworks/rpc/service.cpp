#include "service.h"

grpc::Status Counter::Count(grpc::ServerContext*, const lesson::Request* request,
                            lesson::Reply* reply) {
    // 输入只读，结果写到调用方提供的回复对象中。
    reply->set_dimensions(request->coordinates_size());
    return grpc::Status::OK;
}
