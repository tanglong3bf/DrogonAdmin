#pragma once

#include "application/iam/auth/AuthService.h"
#include "application/iam/auth/LoginRequest.h"
#include <drogon/HttpController.h>

using namespace drogon;

class AuthController : public drogon::HttpController<AuthController>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::login, "/login", Post, Options);
    ADD_METHOD_TO(AuthController::refresh, "/refresh", Post, Options);
    ADD_METHOD_TO(AuthController::logout, "/logout", Post, Options);
    ADD_METHOD_TO(AuthController::getCaptcha,
                  "/captcha?old_captcha_id={}",
                  Get,
                  Options);
    METHOD_LIST_END

    /**
     * @brief 用户登录接口
     * @param request LoginRequest 登录请求数据
     * @return HttpResponsePtr json格式的响应体，内部数据为 LoginResponse
     *
     * @see LoginRequest
     * @see LoginResponse
     * @see AuthService::login
     */
    Task<HttpResponsePtr> login(const HttpRequestPtr,
                                const LoginRequest request) const;

    /**
     * @brief 刷新access token接口
     *
     * 从HttpOnly Cookie中读取refresh token，响应体返回新的access token，
     * 同时重置Cookie过期时间（滑动续期）
     */
    Task<HttpResponsePtr> refresh(const HttpRequestPtr req) const;

    /**
     * @brief 登出接口
     *
     * 删除refresh token并把当前access token加入黑名单，同时清除refresh
     * token Cookie。该接口在白名单中，access token已过期时也能正常登出。
     */
    Task<HttpResponsePtr> logout(const HttpRequestPtr req) const;

    /**
     * @brief 获取验证码接口
     * @param oldCaptchaId 旧的验证码id，用于清除redis缓存
     * @return HttpResponsePtr 验证码id存放于响应头X-Captcha-Id中，响应体为 png
     * 格式的图片
     */
    Task<HttpResponsePtr> getCaptcha(const HttpRequestPtr,
                                     const std::string_view oldCaptchaId) const;

  private:
    /**
     * @brief 写入refresh token Cookie
     *
     * HttpOnly + SameSite=Lax + Path=/refresh，Secure由配置
     * custom_config.refresh_cookie_secure决定（开发环境默认关闭）
     */
    void appendRefreshCookie(const HttpResponsePtr &resp,
                             std::string_view refreshToken) const;

    /**
     * @brief 清除refresh token Cookie，属性需与写入时一致
     */
    void clearRefreshCookie(const HttpResponsePtr &resp) const;

  private:
    AuthServicePtr authService_{
        drogon::DrClassMap::getSingleInstance<AuthService>()};
    AuthCacheRepoPtr authCacheRepo_{
        drogon::DrClassMap::getSingleInstance<AuthCacheRepoBase>()};
};
