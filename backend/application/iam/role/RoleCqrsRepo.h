#pragma once

#include "dto/RoleQueryRequest.h"
#include "dto/AssignableRoleResponse.h"
#include "dto/EnabledPermissionResponse.h"
#include "dto/PermissionResponse.h"
#include "dto/RoleResponse.h"
#include "domain/models/SysRole.h"
#include "common/framework/DrAdminObject.hpp"
#include "common/util/PaginatedResponse.hpp"
#include "SqlGenerator/src/SqlGenerator.h"
#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>
#include <string>
#include <vector>

/**
 * 角色查询仓库
 */
class RoleCqrsRepo : public DrAdminObject<RoleCqrsRepo>
{
    using SysRole = drogon_model::drogon_admin_db::SysRole;
    using RoleMapper = drogon::orm::CoroMapper<SysRole>;
    using SysRoleDept = drogon_model::drogon_admin_db::SysRoleDept;
    using RoleDeptMapper = drogon::orm::CoroMapper<SysRoleDept>;

  public:
    /**
     * @brief 带条件分页查询角色列表
     */
    drogon::Task<PaginatedResponse<RoleResponse>> getRolePage(
        const RoleQueryRequest &request,
        const drogon::AttributesPtr &attr) const;

    /**
     * @brief 获取指定部门可分配的角色
     */
    drogon::Task<std::vector<AssignableRoleResponse>> getAssignableRoles(
        const std::int32_t deptId) const;

    /**
     * @brief 查询某角色在指定模块下的权限配置
     *
     * @param roleId 角色id
     * @param moduleId 模块id
     * @return 权限配置列表
     */
    drogon::Task<std::vector<PermissionResponse>>
    getPermissionsByRoleIdAndModuleId(std::int32_t roleId,
                                      std::int32_t moduleId) const;

    /**
     * @brief 按角色id列表获取角色代码
     *
     * @param roleIds 角色id列表，为空时直接返回空列表
     * @return 角色代码列表，按角色id排序
     */
    drogon::Task<std::vector<std::string>> getRoleCodesByIds(
        const std::vector<std::int32_t> &roleIds) const;

    /**
     * @brief 按角色id列表获取已启用权限
     *
     * 多角色授予同一功能时取最窄scope
     *
     * @param roleIds 角色id列表，为空时直接返回空列表
     * @return 已启用权限列表，按功能代码排序
     */
    drogon::Task<std::vector<EnabledPermissionResponse>>
    getEnabledPermissionsByRoleIds(
        const std::vector<std::int32_t> &roleIds) const;

  protected:
    std::vector<Role> buildList(const drogon::orm::Result &dbResult) const;
    std::vector<RoleResponse> buildRoleResponseList(
        const std::vector<Role> &roleList) const;
    std::vector<AssignableRoleResponse> buildAssignableList(
        const drogon::orm::Result &dbResult) const;
    std::vector<PermissionResponse> buildPermissionList(
        const drogon::orm::Result &dbResult) const;

  private:
    /**
     * @brief 统计指定部门可用的指定名称的角色数量
     */
    drogon::Task<std::size_t> countByNameAndDeptId(
        const std::optional<std::string> &name,
        const std::optional<std::int32_t> &deptId) const;

    static tl::sql::SqlGenerator *sqlGenerator();
    static drogon::orm::DbClientPtr dbClient();
    static RoleMapper roleMapper();
    static RoleDeptMapper roleDeptMapper();
};

using RoleCqrsRepoPtr = std::shared_ptr<RoleCqrsRepo>;
