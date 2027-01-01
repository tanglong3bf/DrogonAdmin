#pragma once

#include "ActionRequest.h"
#include "PriorityRequest.h"
#include <json/value.h>
#include <drogon/HttpRequest.h>

class ActionUpdateRequest
{
  public:
    ActionUpdateRequest() = default;
    ActionUpdateRequest(const Json::Value &json);

    GETTER(actions)
    GETTER(priorities)
    GETTER(version)
    GETTER(dependencyActionIds)
    GETTER(dependencyPriorities)

  private:
    std::vector<ActionRequest> actions_;
    std::vector<PriorityRequest> priorities_;
    std::int32_t version_;
    std::vector<std::int32_t> dependencyActionIds_;      ///< 跨模块前置功能ID
    std::vector<PriorityRequest> dependencyPriorities_;  ///< 跨模块依赖连线
};

namespace drogon
{
template <>
ActionUpdateRequest fromRequest(const HttpRequest &req);
}  // namespace drogon
