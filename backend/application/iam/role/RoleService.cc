#include "RoleService.h"

#include "common/exception/BusinessException.h"

using namespace std;
using namespace drogon;
using namespace drogon::orm;

Task<> RoleService::deleteExcludingDept(const std::int32_t deptId,
                                        const DbClientPtr &dbClient) const
{
    auto roleDepts =
        co_await roleRepository_->getExcludingDeptByDeptId(deptId, dbClient);
    for (auto &roleDept : roleDepts)
    {
        roleDept.markDeleted();
    }
    co_await roleRepository_->saveRoleDepts(roleDepts, dbClient);
    LOG_INFO << "删除部门关联：清理角色-部门关联，deptId=" << deptId
             << ", 清理数量=" << roleDepts.size();
}

Task<> RoleService::deletePermissionsByActionIds(
    const vector<int32_t> &actionIds,
    const DbClientPtr &dbClient) const
{
    co_await roleRepository_->deletePermissionsByActionIds(actionIds, dbClient);
    LOG_INFO << "删除功能关联：清理功能引用的权限行，功能数="
             << actionIds.size();
}

Task<PaginatedResponse<RoleResponse>> RoleService::getRoleList(
    const RoleQueryRequest &request,
    ResponseHints &hints) const
{
    co_return co_await roleCqrsRepo_->getRolePage(request, hints);
}

Task<> RoleService::createRole(const RoleCreateRequest &request,
                               const std::int32_t createdBy) const
{
    auto role = co_await roleAssembler_->fromCreateRequest(request, createdBy);
    co_await roleRepository_->save(role);
    LOG_INFO << "角色创建成功：roleId="
             << (role.roleId() ? to_string(*role.roleId()) : "(null)")
             << ", name=" << request.name() << ", code=" << request.code()
             << ", createdBy=" << createdBy;
}

Task<> RoleService::updateRole(const std::int32_t roleId,
                               const RoleUpdateRequest request,
                               const std::int32_t updatedBy) const
{
    LOG_DEBUG << "更新角色，roleId=" << roleId << ", updatedBy=" << updatedBy;
    auto role =
        co_await roleRepository_->getById(roleId, RoleRelationFlags::Depts);
    if (!role)
    {
        LOG_WARN << "角色更新失败：不存在的 roleId=" << roleId;
        throw BusinessException{"指定的角色id不存在"};
    }
    co_await roleUpdater_->updateRole(*role, request, updatedBy);
    co_await roleRepository_->save(*role);
    LOG_INFO << "角色更新成功：roleId=" << roleId
             << ", updatedBy=" << updatedBy;
}

Task<> RoleService::deleteRole(const std::int32_t roleId,
                               const std::int32_t version,
                               const std::int32_t deletedBy) const
{
    auto role =
        co_await roleRepository_->getById(roleId, RoleRelationFlags::Depts);
    if (!role)
    {
        // 没有数据，无需操作
        LOG_WARN << "角色删除：幂等跳过，roleId=" << roleId << " 不存在";
        co_return;
    }
    co_await roleHandler_->deleteRole(*role, version, deletedBy);
    co_await roleRepository_->save(*role);
    LOG_INFO << "角色删除成功：roleId=" << roleId
             << ", deletedBy=" << deletedBy;
}

Task<vector<AssignableRoleResponse>> RoleService::getAssignableRoles(
    const std::int32_t deptId) const
{
    co_await deptVerifier_->verifyDepartmentExists(deptId);
    co_return co_await roleCqrsRepo_->getAssignableRoles(deptId);
}

Task<vector<PermissionResponse>> RoleService::getPermissionList(
    int32_t roleId,
    int32_t moduleId) const
{
    co_await roleVerifier_->verifyRoleExists(roleId);
    co_await moduleVerifier_->verifyModuleExists(moduleId);

    co_return co_await roleCqrsRepo_->getPermissionsByRoleIdAndModuleId(
        roleId, moduleId);
}

Task<> RoleService::updatePermissionList(int32_t roleId,
                                         int32_t moduleId,
                                         const PermissionUpdateRequest &request,
                                         int32_t updatedBy) const
{
    auto role =
        co_await roleRepository_->getById(roleId,
                                          RoleRelationFlags::Permissions,
                                          moduleId);
    // 角色必须存在
    if (!role)
    {
        LOG_WARN << "角色权限列表更新失败：不存在的 roleId=" << roleId;
        throw BusinessException{"指定的角色id不存在"};
    }
    co_await roleUpdater_->updatePermissions(*role,
                                             moduleId,
                                             request,
                                             updatedBy);
    co_await roleRepository_->savePermissions(*role, updatedBy);

    LOG_INFO << "角色权限更新成功：roleId=" << roleId
             << ", moduleId=" << moduleId << ", updatedBy=" << updatedBy
             << ", 权限数量=" << request.permissions().size();
}
