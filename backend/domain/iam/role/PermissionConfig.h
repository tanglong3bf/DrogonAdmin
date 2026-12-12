#pragma once

#include "Scope.h"
#include "common/util/Utilities.hpp"
#include <cstdint>

/**
 * @brief 权限配置（用于优先级校验）
 */
class PermissionConfig
{
  public:
    explicit PermissionConfig(std::int32_t actionId, bool enabled, Scope scope);

    [[nodiscard]] bool operator==(const PermissionConfig &rhs) const = default;

    GETTER(actionId);
    GETTER(enabled);
    GETTER(scope);

  private:
    std::int32_t actionId_;
    bool enabled_;
    Scope scope_;
};

/**
 * @brief 功能优先级关系（用于权限优先级校验）
 */
class PermissionPriority
{
  public:
    explicit PermissionPriority(std::int32_t highId, std::int32_t lowId);

    GETTER(highId);
    GETTER(lowId);

  private:
    std::int32_t highId_;
    std::int32_t lowId_;
};
