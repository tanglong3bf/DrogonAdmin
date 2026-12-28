#include "ChangePasswordRequest.h"

#include "common/exception/BusinessException.h"
#include "common/util/ParamGetter.hpp"
#include <drogon/HttpRequest.h>

using namespace std;
using namespace drogon_admin::util;

namespace drogon
{
template <>
ChangePasswordRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    ChangePasswordRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

ChangePasswordRequest::ChangePasswordRequest(const Json::Value &json)
{
    oldPassword_ = getParam<string, true>(json, "old_password", {6, 20});
    newPassword_ = getParam<string, true>(json, "new_password", {6, 20});
    if (oldPassword_ == newPassword_)
    {
        throw BusinessException("新旧密码不能相同",
                                drogon::k422UnprocessableEntity);
    }
    version_ = getParam<int32_t, true>(json, "version", {0, -1});
}
