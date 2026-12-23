#include "UserUpdateRequest.h"

#include "common/util/ParamGetter.hpp"
#include "common/util/rangesUtils.hpp"
#include "common/exception/BusinessException.h"
#include <drogon/HttpRequest.h>

using namespace std;
using namespace drogon_admin::util;

namespace drogon
{
template <>
UserUpdateRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    UserUpdateRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

UserUpdateRequest::UserUpdateRequest(const Json::Value &json)
{
    nickname_ = getParam<std::string>(json, "nickname");
    const auto sexInt = getParam<int32_t>(json, "sex");
    if (sexInt)
    {
        sex_ = sexFromValue(*sexInt);
    }

    deptId_ = getParam<int32_t>(json, "dept_id", {0, -1});
    phoneNumber_ =
        getParam<string, false, true>(json, "phone_number").to<PhoneNumber>();
    email_ = getParam<string, false, true>(json, "email").to<Email>();
    const auto statusInt = getParam<int32_t>(json, "status");
    if (statusInt)
    {
        status_ = statusFromValue(*statusInt);
    }
    version_ = getParam<int32_t, true>(json, "version", {0, -1});
    roleIds_ = getParam<std::vector<int32_t>>(json, "role_ids", {0, -1});
    if (roleIds_ &&
        drogon_admin::ranges_utils::hasDuplicate(*roleIds_, std::identity{}))
    {
        throw BusinessException("role_ids中存在重复项",
                                drogon::k422UnprocessableEntity);
    }
}
