#pragma once

#include "Scope.h"
#include "domain/models/SysPermission.h"
#include "common/util/Utilities.hpp"
#include "common/framework/domain/AuditableEntity.h"
#include "common/framework/domain/ChangeableEntity.h"
#include <cstdint>

/**
 * @brief 权限（角色对功能的授权配置）
 */
class Permission : public AuditableEntity, public ChangeableEntity
{
    using SysPermission = drogon_model::drogon_admin_db::SysPermission;
    friend class Role;
    friend class RoleRepository;

    /**
     * @brief 准备必备参数的构造
     */
    Permission(std::int32_t roleId,
               std::int32_t moduleId,
               std::int32_t actionId,
               bool enabled,
               Scope scope);

    /**
     * @brief 准备必备参数以及创建者id的构造
     */
    Permission(std::int32_t roleId,
               std::int32_t moduleId,
               std::int32_t actionId,
               bool enabled,
               Scope scope,
               std::int32_t createdBy);

    /// @group 和model类互转
    /// @{
    explicit Permission(const SysPermission &sysPermission);
    explicit operator SysPermission() const;
    /// @}

  public:
    GETTER(roleId);
    GETTER(moduleId);
    GETTER(actionId);
    GETTER(enabled);
    GETTER(scope);

    /**
     * @brief 更新权限配置
     */
    void updateInfo(bool enabled, Scope scope, std::int32_t updatedBy);

  private:
    std::int32_t roleId_;
    std::int32_t moduleId_;
    std::int32_t actionId_;
    bool enabled_;
    Scope scope_;
};
