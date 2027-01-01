#pragma once

#include "application/iam/menu/MenuResponse.h"
#include "application/org/user/dto/UserResponse.h"
#include <drogon/HttpResponse.h>
#include <jsoncpp/json/value.h>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief 用户登录响应数据封装类
 *
 * @see AuthService::login
 */
class LoginResponse
{
  public:
    LoginResponse(std::string_view accessToken,
                  std::string_view refreshToken,
                  const UserResponse &user,
                  std::vector<MenuResponse> menuList)
        : accessToken_{accessToken},
          refreshToken_{refreshToken},
          user_{user},
          menuList_{std::move(menuList)}
    {
    }

    Json::Value toJson() const;

    /**
     * @brief 刷新令牌，仅用于写入HttpOnly Cookie，不出现在响应体中
     */
    const std::string &refreshToken() const
    {
        return refreshToken_;
    }

  private:
    std::string accessToken_;             ///< 访问令牌
    std::string refreshToken_;            ///< 刷新令牌
    UserResponse user_;                   ///< 用户
    std::vector<MenuResponse> menuList_;  ///< 可访问的菜单树
};

namespace drogon
{
template <>
HttpResponsePtr toResponse(const LoginResponse &response);
}  // namespace drogon
