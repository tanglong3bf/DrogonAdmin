#pragma once

#include "domain/models/SysPermission.h"
#include "common/util/Utilities.hpp"
#include "common/framework/domain/AuditableEntity.h"
#include "common/framework/domain/ChangeableEntity.h"
#include <cstdint>

/**
 * @brief 数据权限范围
 */
enum class Scope : std::int16_t
{
    All = 0,                       ///< 不限制
    CurrentDeptAndChildDepts = 1,  ///< 本部门及所有子部门
    CurrentDept = 2,               ///< 本部门
    CurrentUser = 3                ///< 本人
};

/**
 * @brief 权限（角色对功能的授权配置）
 */
class Permission : public AuditableEntity, public ChangeableEntity
{
    using SysPermission = drogon_model::drogon_admin_db::SysPermission;
    friend class RoleCqrsRepo;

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
