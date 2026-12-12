#pragma once

#include "LoginRequest.h"
#include "LoginResponse.h"
#include "CaptchaResponse.h"
#include "application/iam/role/RoleCqrsRepo.h"
#include "application/iam/menu/MenuCqrsRepo.h"
#include "domain/cache/AuthCacheRepo.h"
#include "domain/org/user/UserRepository.h"
#include "common/framework/DrAdminObject.hpp"
#include <drogon/DrClassMap.h>
#include <drogon/HttpAppFramework.h>
#include <drogon/utils/coroutine.h>
#include <cstdint>
#include <memory>

class AuthService : public DrAdminObject<AuthService>
{
  public:
    /**
     * @brief 处理登录请求
     *
     * @see AuthController::login
     * @see LoginRequest
     * @see LoginResponse
     * @see tl::jwt::JwtUtil
     */
    drogon::Task<LoginResponse> login(const LoginRequest &request) const
        noexcept(false);

    /**
     * @brief 使用refresh token换取新的access token
     *
     * 对于refresh token，重置其过期时间（滑动续期）；
     * 用户不存在或已被禁用时删除refresh token并返回401
     *
     * @param refreshToken 刷新令牌
     * @return 新的access token
     */
    drogon::Task<std::string> refresh(std::string_view refreshToken) const
        noexcept(false);

    /**
     * @brief 登出
     *
     * 删除refresh token，并把当前access token的jti按剩余有效期加入黑名单，
     * 使其立即失效。
     *
     * @param refreshToken 刷新令牌（来自Cookie）
     * @param jti access token的唯一标识
     * @param expiresAt access token的过期时间戳（秒）
     */
    drogon::Task<> logout(std::string_view refreshToken,
                          std::string_view jti,
                          std::int64_t expiresAt) const noexcept(false);

    /**
     * @brief 生成验证码图片
     *
     * @param width 图片宽度
     * @param height 图片高度
     * @param font_path 字体路径
     * @return CaptchaResponse
     */
    CaptchaResponse renderCaptchaPng(int width,
                                     int height,
                                     const std::string &font_path);

  private:
    /**
     * @brief 生成验证码文本
     *
     * @param len 长度
     * @return std::string
     */
    std::string genCaptchaText(int len = 4);

    /**
     * @brief 构建JWT载荷
     *
     * 含用户id、角色代码列表、已启用权限，登录与刷新令牌共用
     */
    drogon::Task<Json::Value> buildJwtData(const User &user) const;

  private:
    UserRepositoryPtr userRepository_{
        drogon::DrClassMap::getSingleInstance<UserRepository>()};
    AuthCacheRepoPtr authCacheRepo_{
        drogon::DrClassMap::getSingleInstance<AuthCacheRepoBase>()};
    MenuCqrsRepoPtr menuCqrsRepo_{
        drogon::DrClassMap::getSingleInstance<MenuCqrsRepo>()};
    RoleCqrsRepoPtr roleCqrsRepo_{
        drogon::DrClassMap::getSingleInstance<RoleCqrsRepo>()};
};

using AuthServicePtr = std::shared_ptr<AuthService>;
