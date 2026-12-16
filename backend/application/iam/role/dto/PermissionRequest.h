#pragma once

#include "domain/iam/role/Scope.h"
#include "common/util/Utilities.hpp"
#include <json/value.h>

struct PermissionRequest
{
    PermissionRequest() = default;
    PermissionRequest(const Json::Value &json);

    GETTER(actionId)
    GETTER(enabled)
    GETTER(scope)

  private:
    std::int32_t actionId_;
    bool enabled_;
    Scope scope_;
};
