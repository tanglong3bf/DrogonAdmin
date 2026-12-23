#pragma once

#include "RoleAssembler.h"
#include "RoleCqrsRepo.h"
#include "RoleUpdater.h"
#include "dto/PermissionUpdateRequest.h"
#include "dto/RoleQueryRequest.h"
#include "dto/RoleResponse.h"
#include "dto/AssignableRoleResponse.h"
#include "dto/RoleCreateRequest.h"
#include "dto/RoleUpdateRequest.h"
#include "dto/PermissionResponse.h"
#include "domain/iam/role/RoleHandler.h"
#include "domain/iam/role/RoleRepository.h"
#include "domain/iam/role/RoleVerifier.h"
#include "domain/org/dept/DeptVerifier.h"
#include "common/framework/DrAdminObject.hpp"
#include "common/util/PaginatedResponse.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>
#include <memory>

/**
 * @brief 角色服务
 */
class RoleService : public DrAdminObject<RoleService>
{
  public:
    /**
     * @brief 删除部门时，删除排除该部门的角色关联数据
     */
    drogon::Task<> deleteExcludingDept(
        const std::int32_t deptId,
        const drogon::orm::DbClientPtr &dbClient =
            drogon::app().getDbClient()) const;

    /**
     * @brief 删除功能时，清理引用这些功能的权限行
     */
    drogon::Task<> deletePermissionsByActionIds(
        const std::vector<std::int32_t> &actionIds,
        const drogon::orm::DbClientPtr &dbClient =
            drogon::app().getDbClient()) const;

    /**
     * @brief 带条件分页查询角色列表
     */
    drogon::Task<PaginatedResponse<RoleResponse>> getRoleList(
        const RoleQueryRequest &request,
        ResponseHints &hints) const;

    /**
     * @brief 创建角色
     */
    drogon::Task<> createRole(const RoleCreateRequest &request,
                              const std::int32_t createdBy) const;

    /**
     * @brief 更新角色
     */
    drogon::Task<> updateRole(const std::int32_t roleId,
                              const RoleUpdateRequest request,
                              const std::int32_t updatedBy) const;

    /**
     * @brief 删除角色
     */
    drogon::Task<> deleteRole(std::int32_t roleId,
                              std::int32_t version,
                              std::int32_t deletedBy) const;

    /**
     * @brief 获取指定部门可以分配的角色
     */
    drogon::Task<std::vector<AssignableRoleResponse>> getAssignableRoles(
        const std::int32_t deptId) const;

    /**
     * @brief 获取某角色在某模块下的所有功能权限
     */
    drogon::Task<std::vector<PermissionResponse>> getPermissionList(
        std::int32_t roleId,
        std::int32_t moduleId) const;

    /**
     * @brief 更新某角色在某模块下的功能权限
     */
    drogon::Task<> updatePermissionList(int32_t roleId,
                                        int32_t moduleId,
                                        const PermissionUpdateRequest &request,
                                        int32_t updatedBy) const;

  private:
    RoleRepositoryPtr roleRepository_{
        drogon::DrClassMap::getSingleInstance<RoleRepository>()};
    RoleCqrsRepoPtr roleCqrsRepo_{
        drogon::DrClassMap::getSingleInstance<RoleCqrsRepo>()};
    RoleAssemblerPtr roleAssembler_{
        drogon::DrClassMap::getSingleInstance<RoleAssembler>()};
    RoleHandlerPtr roleHandler_{
        drogon::DrClassMap::getSingleInstance<RoleHandler>()};
    RoleUpdaterPtr roleUpdater_{
        drogon::DrClassMap::getSingleInstance<RoleUpdater>()};
    RoleVerifierPtr roleVerifier_{
        drogon::DrClassMap::getSingleInstance<RoleVerifier>()};
    // 耦合
    DeptVerifierPtr deptVerifier_{
        drogon::DrClassMap::getSingleInstance<DeptVerifier>()};
    ModuleVerifierPtr moduleVerifier_{
        drogon::DrClassMap::getSingleInstance<ModuleVerifier>()};
};

using RoleServicePtr = std::shared_ptr<RoleService>;
