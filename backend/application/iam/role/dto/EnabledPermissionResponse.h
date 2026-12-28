#pragma once

#include "common/util/Utilities.hpp"
#include <cstdint>
#include <string>
#include <string_view>

/**
 * @brief 用户已启用的权限（功能代码 + 最窄scope）
 */
struct EnabledPermissionResponse
{
    EnabledPermissionResponse(std::string_view code, std::int16_t scope);

    GETTER(code)
    GETTER(scope)

  private:
    const std::string code_;    ///< 功能代码
    const std::int16_t scope_;  ///< 权限范围，多角色授予同一功能时取最窄
};
