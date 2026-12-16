#include "PermissionUpdateRequest.h"

#include "common/exception/BusinessException.h"
#include "common/util/ParamGetter.hpp"
#include <drogon/HttpRequest.h>
#include <utility>

using namespace drogon_admin::util;

namespace drogon
{
template <>
PermissionUpdateRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    PermissionUpdateRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

PermissionUpdateRequest::PermissionUpdateRequest(const Json::Value &json)
{
    version_ = getParam<int32_t, true>(json, "version", {0, -1});
    if (!json.isMember("permissions"))
    {
        throw BusinessException("permissions不能缺失",
                                drogon::k422UnprocessableEntity);
    }
    if (!json["permissions"].isArray())
    {
        throw BusinessException("permissions必须是一个数组",
                                drogon::k422UnprocessableEntity);
    }
    for (const auto &itemInReq : json["permissions"])
    {
        PermissionRequest item{itemInReq};
        // 参数合法性检查
        for (const auto &itemProcessed : permissions_)
        {
            if (itemProcessed.actionId() == item.actionId())
            {
                throw BusinessException("permissions中存在重复项",
                                        drogon::k422UnprocessableEntity);
            }
        }
        permissions_.push_back(std::move(item));
    }
}
