#include "UserCreateRequest.h"

#include "common/util/ParamGetter.hpp"
#include "common/util/rangesUtils.hpp"
#include "common/exception/BusinessException.h"
#include <drogon/HttpRequest.h>

using namespace std;
using namespace drogon_admin::util;

namespace drogon
{
template <>
UserCreateRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    UserCreateRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

UserCreateRequest::UserCreateRequest(const Json::Value &json)
{
    username_ = getParam<string, true>(
        json,
        "username",
        {6, 20},
        [](const std::string &username) noexcept -> std::string {
            for (const char c : username)
            {
                if (!isalnum(static_cast<unsigned char>(c)) && c != '_')
                {
                    return "用户名只支持字母、数字和下划线";
                }
            }
            return "";
        });
    nickname_ = getParam<string, true>(json, "nickname", {1, 50});

    sex_ = sexFromValue(getParam<int32_t, true>(json, "sex"));

    deptId_ = getParam<int32_t, true>(json, "dept_id", {0, -1});
    const auto phoneNumber = getParam<string>(json, "phone_number");
    if (phoneNumber)
    {
        phoneNumber_ = PhoneNumber{*phoneNumber};
    }
    const auto email = getParam<string>(json, "email");
    if (email)
    {
        email_ = Email{*email};
    }

    status_ = statusFromValue(getParam<int32_t, true>(json, "status"));

    roleIds_ = getParam<vector<int32_t>>(json, "role_ids");
    if (roleIds_ &&
        drogon_admin::ranges_utils::hasDuplicate(*roleIds_, std::identity{}))
    {
        throw BusinessException("role_ids中存在重复项",
                                drogon::k422UnprocessableEntity);
    }
}
