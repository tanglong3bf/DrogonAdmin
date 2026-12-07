#include "RoleService.h"

#include <unordered_map>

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

Task<PaginatedResponse<RoleResponse>> RoleService::getRoleList(
    const RoleQueryRequest &request,
    const AttributesPtr &attr) const
{
    const size_t count =
        co_await roleCqrsRepo_->countByNameAndDeptId(request.name(),
                                                     request.deptId());

    if (count == 0)
    {
        co_return PaginatedResponse<RoleResponse>{1, request.pageSize(), 0, {}};
    }

    const size_t maxPage =
        (count + request.pageSize() - 1) / request.pageSize();
    const auto list =
        co_await roleCqrsRepo_->getRoleList(request, maxPage, attr);

    co_return PaginatedResponse<RoleResponse>{maxPage < request.page()
                                                  ? maxPage
                                                  : request.page(),
                                              request.pageSize(),
                                              count,
                                              list};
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
    auto role = co_await roleRepository_->getById(roleId);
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
    auto role = co_await roleRepository_->getById(roleId);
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

    // 按 role_id + module_id 查权限配置
    const auto permissions =
        co_await roleCqrsRepo_->getPermissionsByRoleIdAndModuleId(roleId,
                                                                  moduleId);
    if (permissions.empty())
    {
        co_return {};
    }

    // 按模块查功能点，补齐名称等展示字段
    const auto actions =
        co_await moduleRepository_->getActionsByModuleId(moduleId);
    unordered_map<int32_t, const Action *> actionById;
    for (const auto &action : actions)
    {
        actionById[static_cast<int32_t>(action.actionId())] = &action;
    }

    // 权限与功能点一一对应
    vector<PermissionResponse> result;
    result.reserve(permissions.size());
    for (const auto &permission : permissions)
    {
        const auto &action = *actionById.at(permission.actionId());
        result.emplace_back(permission,
                            action.name(),
                            action.code(),
                            action.hasDataPermission());
    }
    co_return result;
}
