#pragma once

#include "Role.h"
#include "RoleDept.h"
#include "domain/models/SysPermission.h"
#include "domain/models/SysRoleDept.h"
#include "common/framework/DrAdminObject.hpp"
#include "SqlGenerator/src/SqlGenerator.h"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/utils/coroutine.h>
#include <memory>
#include <vector>

/**
 * 关联查询标记
 */
enum class RoleRelationFlags : std::uint8_t
{
    None = 0,
    Depts = 1,
    Permissions = 2
};

[[nodiscard]] constexpr RoleRelationFlags operator|(
    RoleRelationFlags lhs,
    RoleRelationFlags rhs) noexcept
{
    return static_cast<RoleRelationFlags>(static_cast<std::uint8_t>(lhs) |
                                          static_cast<std::uint8_t>(rhs));
}

[[nodiscard]] constexpr RoleRelationFlags operator&(
    RoleRelationFlags lhs,
    RoleRelationFlags rhs) noexcept
{
    return static_cast<RoleRelationFlags>(static_cast<std::uint8_t>(lhs) &
                                          static_cast<std::uint8_t>(rhs));
}

constexpr RoleRelationFlags &operator|=(RoleRelationFlags &lhs,
                                        RoleRelationFlags rhs) noexcept
{
    lhs = lhs | rhs;
    return lhs;
}

[[nodiscard]] constexpr bool hasFlag(RoleRelationFlags value,
                                     RoleRelationFlags flag) noexcept
{
    return (value & flag) == flag;
}

/**
 * @brief 角色仓库
 */
class RoleRepository : public DrAdminObject<RoleRepository>
{
    using DbClientPtr = drogon::orm::DbClientPtr;
    using SqlGenerator = tl::sql::SqlGenerator;
    using SysRole = drogon_model::drogon_admin_db::SysRole;
    using RoleMapper = drogon::orm::CoroMapper<SysRole>;
    using SysRoleDept = drogon_model::drogon_admin_db::SysRoleDept;
    using RoleDeptMapper = drogon::orm::CoroMapper<SysRoleDept>;
    using SysPermission = drogon_model::drogon_admin_db::SysPermission;
    using PermissionMapper = drogon::orm::CoroMapper<SysPermission>;

  public:
    /**
     * @brief 统计部门被正向关联的次数
     */
    drogon::Task<std::size_t> countBelongDept(
        const std::int32_t deptId,
        const DbClientPtr & = drogon::app().getDbClient()) const;

    /**
     * @brief 获取部门被哪些角色排除
     */
    drogon::Task<std::vector<RoleDept>> getExcludingDeptByDeptId(
        const std::int32_t deptId,
        const DbClientPtr & = drogon::app().getDbClient()) const;

    /**
     * @brief 存储关联数据
     */
    drogon::Task<> saveRoleDepts(
        const std::vector<RoleDept> &roleDeptList,
        const DbClientPtr & = drogon::app().getDbClient()) const;

    /**
     * @brief 按照名称统计角色数量
     */
    drogon::Task<std::size_t> countByName(std::string_view name) const;

    /**
     * @brief 按照角色代码统计角色数量
     */
    drogon::Task<std::size_t> countByCode(std::string_view code) const;

    /**
     * @brief 按照id列表统计角色数量
     */
    drogon::Task<std::size_t> countByIds(
        const std::vector<std::int32_t> &roleIds) const;
    /**
     * @brief 存储角色
     */
    drogon::Task<> save(Role &role) const;

    /**
     * @brief 根据id获取角色
     */
    drogon::Task<std::optional<Role>> getById(
        std::int32_t roleId,
        RoleRelationFlags relationFlags = RoleRelationFlags::None,
        std::optional<std::int32_t> moduleId = std::nullopt) const;

    /**
     * @brief 根据id列表获取角色
     */
    drogon::Task<std::vector<Role>> getByIds(
        const std::vector<std::int32_t> &roleIds,
        const bool withRelation) const;

    /**
     * @brief 统计指定功能列表被使用的次数
     */
    drogon::Task<std::size_t> countPermissionByActionIds(
        const std::vector<int32_t> &actionIds) const;

    /**
     * @brief 获取指定角色对指定功能列表的授权配置
     * 用于跨模块前置功能的优先级校验，未配置的功能不在返回结果中（视为未启用）
     */
    drogon::Task<std::vector<PermissionConfig>> getPermissionConfigsByActionIds(
        std::int32_t roleId,
        const std::vector<std::int32_t> &actionIds) const;

    /**
     * @brief 保存指定角色的权限配置，同时递增角色版本号
     */
    drogon::Task<> savePermissions(const Role &role,
                                   std::int32_t updatedBy) const;

    /**
     * @brief 删除引用指定功能的权限行
     */
    drogon::Task<> deletePermissionsByActionIds(
        const std::vector<std::int32_t> &actionIds,
        const DbClientPtr &dbClient = drogon::app().getDbClient()) const;

  protected:
    std::vector<Role> buildRoleList(
        const std::vector<SysRole> &sysRoleList) const;
    std::vector<RoleDept> buildRoleDeptList(
        const std::vector<SysRoleDept> &sysRoleDeptList) const;

    std::string idListToString(const std::vector<std::int32_t> &roleIds) const;

  private:
    static SqlGenerator *sqlGenerator();
    static RoleMapper roleMapper(
        const DbClientPtr &dbClient = drogon::app().getDbClient());
    static RoleDeptMapper roleDeptMapper(
        const DbClientPtr &dbClient = drogon::app().getDbClient());
    static PermissionMapper permissionMapper(
        const DbClientPtr &dbClient = drogon::app().getDbClient());
};

using RoleRepositoryPtr = std::shared_ptr<RoleRepository>;
