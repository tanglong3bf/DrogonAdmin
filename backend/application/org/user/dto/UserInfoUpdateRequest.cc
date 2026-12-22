#include "UserInfoUpdateRequest.h"

#include "common/util/ParamGetter.hpp"
#include <drogon/HttpRequest.h>

using namespace std;
using namespace drogon_admin::util;

namespace drogon
{
template <>
UserInfoUpdateRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    UserInfoUpdateRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

UserInfoUpdateRequest::UserInfoUpdateRequest(const Json::Value &json)
{
    nickname_ = getParam<std::string>(json, "nickname", {1, 50});
    const auto sexInt = getParam<int32_t>(json, "sex");
    if (sexInt)
    {
        sex_ = sexFromValue(*sexInt);
    }

    phoneNumber_ =
        getParam<string, false, true>(json, "phone_number").to<PhoneNumber>();
    email_ = getParam<string, false, true>(json, "email").to<Email>();
    version_ = getParam<int32_t, true>(json, "version", {0, -1});
}
