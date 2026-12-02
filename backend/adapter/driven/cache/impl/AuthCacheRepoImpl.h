#pragma once

#include "adapter/driven/cache/RedisWrapper.h"
#include "domain/cache/AuthCacheRepo.h"
#include <drogon/DrClassMap.h>

class AuthCacheRepoImpl : public AuthCacheRepo<AuthCacheRepoImpl>
{
  public:
    /**
     * @brief 保存验证码
     */
    void saveCaptcha(std::string_view key,
                     std::string_view captcha,
                     std::uint32_t expireTime = 120) const override;

    /**
     * @brief 获取验证码
     */
    virtual drogon::Task<std::string> getCaptcha(
        std::string_view key) const override;

    /**
     * @brief 删除验证码
     */
    virtual void removeCaptcha(std::string_view key) const override;

    /**
     * @brief 增加用户登录失败次数，如果达到五次，锁定用户
     */
    virtual void addLoginFailCountOrLock(
        std::string_view username) const override;

    /**
     * @brief 检查用户是否锁定
     */
    virtual drogon::Task<bool> checkUserIsLocked(
        std::string_view username) const override;

    /**
     * @brief 删除用户登录失败次数
     */
    virtual drogon::Task<> removeLoginFailCount(
        std::string_view username) const override;

    /**
     * @brief 保存refresh token，值为用户id，同时重置过期时间
     */
    drogon::Task<> saveRefreshToken(std::string_view token,
                                    std::int32_t userId) const override;

    /**
     * @brief 获取refresh token对应的用户id，不存在时返回std::nullopt
     */
    drogon::Task<std::optional<std::string>> getRefreshToken(
        std::string_view token) const override;

    /**
     * @brief 删除refresh token
     */
    void removeRefreshToken(std::string_view token) const override;

    /**
     * @brief 将access token的jti加入黑名单，ttl为剩余有效期（秒）
     */
    drogon::Task<> blacklistAccessToken(std::string_view jti,
                                        std::uint32_t ttlSeconds) const override;

    /**
     * @brief 检查access token的jti是否在黑名单中
     */
    drogon::Task<bool> isAccessTokenBlacklisted(
        std::string_view jti) const override;

  private:
    RedisWrapperPtr redisWrapper_{
        drogon::DrClassMap::getSingleInstance<RedisWrapper>()};
};
