#include "PermissionResponse.h"

using namespace std;

namespace drogon
{
template <>
HttpResponsePtr toResponse(const vector<PermissionResponse> &response)
{
    Json::Value json;
    json["data"] = Json::Value(Json::arrayValue);
    for (const auto &item : response)
    {
        json["data"].append(item.toJson());
    }
    return HttpResponse::newHttpJsonResponse(json);
}
};  // namespace drogon

PermissionResponse::PermissionResponse(int32_t actionId,
                                       string_view name,
                                       string_view code,
                                       bool hasDataPermission,
                                       bool enabled,
                                       int16_t scope)
    : actionId_{actionId},
      name_{name},
      code_{code},
      hasDataPermission_{hasDataPermission},
      enabled_{enabled},
      scope_{scope}
{
}

Json::Value PermissionResponse::toJson() const
{
    Json::Value json;
    json["action_id"] = actionId_;
    json["name"] = name_;
    json["code"] = code_;
    json["has_data_permission"] = hasDataPermission_;
    json["enabled"] = enabled_;
    json["scope"] = scope_;
    return json;
}
