#include "LoginRequest.h"

#include <drogon/HttpRequest.h>
#include "common/exception/BusinessException.h"
#include "common/util/ParamGetter.hpp"

using namespace drogon_admin::util;

namespace drogon
{
template <>
LoginRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    LoginRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

LoginRequest::LoginRequest(const Json::Value &json)
{
    username_ = normalizeAndCheckUsername(
        getParam<std::string, true>(json, "username"));
    password_ = getParam<std::string, true>(json, "password", {6, 20});
    captchaId_ = getParam<std::string, true>(json, "captchaId");
    captcha_ = getParam<std::string, true>(json, "captcha", {4, 4});
}
