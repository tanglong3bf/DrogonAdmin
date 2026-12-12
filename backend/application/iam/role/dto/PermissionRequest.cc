#include "PermissionRequest.h"

#include "common/util/ParamGetter.hpp"

using namespace drogon_admin::util;

PermissionRequest::PermissionRequest(const Json::Value &json)
{
    actionId_ = getParam<int32_t, true>(json, "action_id", {1, -1});
    enabled_ = getParam<bool, true>(json, "enabled");
    auto scopeShort = getParam<int16_t, true>(json, "scope", {0, 3});
    scope_ = static_cast<Scope>(scopeShort);
}
