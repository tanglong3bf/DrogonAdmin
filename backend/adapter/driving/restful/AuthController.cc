#include "AuthController.h"

#include "DrogonJwtUtil/src/JwtUtil.h"
#include "common/exception/BusinessException.h"
#include <drogon/utils/Utilities.h>

using namespace std;
using namespace drogon;

namespace
{
constexpr char kRefreshCookieName[] = "refresh_token";
constexpr char kRefreshCookiePath[] = "/refresh";

// JwtUtil::decode 校验通过后会从 payload 中移除 exp，
// 这里自行解析 JWT 第二段取回 exp
int64_t parseExpFromToken(const string &token)
{
    const auto parts = utils::splitString(token, ".");
    if (parts.size() != 3)
    {
        return 0;
    }
    const auto payloadStr = utils::base64Decode(parts[1]);
    Json::Value payload;
    Json::CharReaderBuilder builder;
    unique_ptr<Json::CharReader> reader(builder.newCharReader());
    if (!reader->parse(payloadStr.data(),
                       payloadStr.data() + payloadStr.size(),
                       &payload,
                       nullptr))
    {
        return 0;
    }
    return payload.get("exp", 0).asInt64();
}
}  // namespace

Task<HttpResponsePtr> AuthController::login(const HttpRequestPtr,
                                            const LoginRequest request) const
{
    const auto response = co_await authService_->login(request);
    auto resp = toResponse(response);
    appendRefreshCookie(resp, response.refreshToken());
    co_return resp;
}

Task<HttpResponsePtr> AuthController::refresh(const HttpRequestPtr req) const
{
    const auto &refreshToken = req->getCookie(kRefreshCookieName);
    if (refreshToken.empty())
    {
        throw BusinessException{"未登录", k401Unauthorized};
    }
    const auto accessToken = co_await authService_->refresh(refreshToken);
    Json::Value json;
    json["data"]["access_token"] = accessToken;
    auto resp = HttpResponse::newHttpJsonResponse(json);
    appendRefreshCookie(resp, refreshToken);
    co_return resp;
}

Task<HttpResponsePtr> AuthController::getCaptcha(
    const HttpRequestPtr,
    const string_view oldCaptchaId) const
{
    // 删除旧的
    if (!oldCaptchaId.empty())
    {
        authCacheRepo_->removeCaptcha(oldCaptchaId);
    }
    const auto customConfig = app().getCustomConfig();
    const auto fontPath =
        customConfig
            .get("captcha_font_path", "resources/fonts/DejaVuSansMono.ttf")
            .asString();
    const auto captchaResponse =
        authService_->renderCaptchaPng(132, 50, fontPath);

    if (!captchaResponse.imageBlob() || captchaResponse.size() == 0)
    {
        throw BusinessException("生成验证码失败");
    }

    auto resp = HttpResponse::newHttpResponse();
    resp->setContentTypeCode(CT_IMAGE_PNG);
    resp->setBody(std::string(reinterpret_cast<const char *>(
                                  captchaResponse.imageBlob().get()),
                              captchaResponse.size()));
    resp->addHeader("access-control-expose-headers", "x-captcha-id");
    resp->addHeader("x-captcha-id", captchaResponse.captchaId());

    co_return resp;
}

Task<HttpResponsePtr> AuthController::logout(const HttpRequestPtr req) const
{
    // access token可能已过期，解析失败时不加入黑名单
    string jti;
    int64_t expiresAt = 0;
    const auto authorization = req->getHeader("Authorization");
    if (authorization.starts_with("Bearer "))
    {
        const auto token = authorization.substr(7);
        static auto *jwtUtil = app().getPlugin<tl::jwt::JwtUtil>();
        const auto result = jwtUtil->decode(token);
        if (result.first == tl::jwt::Result::Ok)
        {
            const auto &payload = *result.second;
            jti = payload.get("jti", "").asString();
            expiresAt = parseExpFromToken(token);
        }
    }

    co_await authService_->logout(req->getCookie(kRefreshCookieName),
                                  jti,
                                  expiresAt);

    auto resp = HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
    clearRefreshCookie(resp);
    co_return resp;
}

void AuthController::appendRefreshCookie(const HttpResponsePtr &resp,
                                         const string_view refreshToken) const
{
    Cookie cookie{kRefreshCookieName, string(refreshToken)};
    cookie.setPath(kRefreshCookiePath);
    cookie.setHttpOnly(true);
    cookie.setSameSite(Cookie::SameSite::kLax);
    cookie.setSecure(
        app().getCustomConfig().get("refresh_cookie_secure", false).asBool());
    cookie.setMaxAge(static_cast<int>(kRefreshTokenExpireSeconds));
    resp->addCookie(std::move(cookie));
}

void AuthController::clearRefreshCookie(const HttpResponsePtr &resp) const
{
    Cookie cookie{kRefreshCookieName, ""};
    cookie.setPath(kRefreshCookiePath);
    cookie.setHttpOnly(true);
    cookie.setSameSite(Cookie::SameSite::kLax);
    cookie.setSecure(
        app().getCustomConfig().get("refresh_cookie_secure", false).asBool());
    // Max-Age=0使浏览器立即删除该Cookie
    cookie.setMaxAge(0);
    resp->addCookie(std::move(cookie));
}
