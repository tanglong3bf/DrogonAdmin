#pragma once

#include "dto/PermissionUpdateRequest.h"
#include "dto/RoleUpdateRequest.h"
#include "domain/iam/module/ModuleRepository.h"
#include "domain/iam/module/ModuleVerifier.h"
#include "domain/iam/role/Permission.h"
#include "domain/iam/role/RoleRepository.h"
#include "domain/iam/role/RoleVerifier.h"
#include "domain/org/dept/DeptVerifier.h"
#include "domain/org/user/UserVerifier.h"
#include "domain/iam/role/Role.h"
#include "common/framework/DrAdminObject.hpp"
#include <drogon/utils/coroutine.h>
#include <memory>

/**
 * @brief 角色更新器
 */
class RoleUpdater : public DrAdminObject<RoleUpdater>
{
  public:
    /**
     * @brief 更新角色
     */
    drogon::Task<> updateRole(Role &role,
                              const RoleUpdateRequest &request,
                              const std::int32_t updatedBy) const;

    /**
     * @brief 更新角色在指定模块下的权限配置
     *
     * @param permissions 角色在该模块下的现有权限，方法内按请求差量修改
     */
    drogon::Task<> updatePermissions(Role &role,
                                     std::int32_t moduleId,
                                     const PermissionUpdateRequest &request,
                                     std::int32_t updatedBy) const;

  private:
    RoleVerifierPtr roleVerifier_{
        drogon::DrClassMap::getSingleInstance<RoleVerifier>()};
    DeptVerifierPtr deptVerifier_{
        drogon::DrClassMap::getSingleInstance<DeptVerifier>()};
    UserVerifierPtr userVerifier_{
        drogon::DrClassMap::getSingleInstance<UserVerifier>()};
    ModuleVerifierPtr moduleVerifier_{
        drogon::DrClassMap::getSingleInstance<ModuleVerifier>()};
    ModuleRepositoryPtr moduleRepository_{
        drogon::DrClassMap::getSingleInstance<ModuleRepository>()};
    RoleRepositoryPtr roleRepository_{
        drogon::DrClassMap::getSingleInstance<RoleRepository>()};
};

using RoleUpdaterPtr = std::shared_ptr<RoleUpdater>;
