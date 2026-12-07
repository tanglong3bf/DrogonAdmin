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

PermissionResponse::PermissionResponse(const Permission &permission,
                                       std::string_view name,
                                       std::string_view code,
                                       bool hasDataPermission)
    : actionId_{permission.actionId()},
      name_{name},
      code_{code},
      hasDataPermission_{hasDataPermission},
      enabled_{permission.enabled()},
      scope_{static_cast<std::int16_t>(permission.scope())}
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
