#pragma once

#include "PermissionRequest.h"
#include "common/util/Utilities.hpp"
#include <json/value.h>
#include <drogon/HttpRequest.h>

struct PermissionUpdateRequest
{
  public:
    PermissionUpdateRequest() = default;
    PermissionUpdateRequest(const Json::Value &json);

    GETTER(version)
    GETTER(permissions)

  private:
    std::int32_t version_;
    std::vector<PermissionRequest> permissions_;
};

namespace drogon
{
template <>
PermissionUpdateRequest fromRequest(const HttpRequest &req);
}  // namespace drogon
