#include "RoleUpdater.h"

#include "domain/iam/module/ActionPriority.h"
#include "domain/iam/role/PermissionConfig.h"
#include "common/exception/BusinessException.h"
#include "common/util/rangesUtils.hpp"
#include <ranges>
#include <unordered_set>
#include <cstdint>

using namespace std;
using namespace drogon;
using namespace drogon_admin;

Task<> RoleUpdater::updateRole(Role &role,
                               const RoleUpdateRequest &request,
                               const int32_t updatedBy) const
{
    if (role.version() != request.version())
    {
        throw BusinessException{"更新期间数据发生变化，更新失败",
                                drogon::k409Conflict};
    }
    const Role oldData = role;

    // 验证
    if (request.name() && role.name() != *request.name())
    {
        co_await roleVerifier_->verifyRoleNameNotDuplicated(*request.name());
    }
    if (request.code() && role.code() != *request.code())
    {
        co_await roleVerifier_->verifyRoleCodeNotDuplicated(*request.code());
    }

    // 基础信息更新
    role.updateBasicInfo(request.name(),
                         request.code(),
                         request.description(),
                         updatedBy);

    // 配额信息更新
    bool isQuotaUpdated = role.updateQuota(request.quotaType(),
                                           request.userQuota(),
                                           request.relationType(),
                                           updatedBy);

    // 关联部门
    if (request.deptIds() && request.deptIds()->size() > 0)
    {
        co_await deptVerifier_->verifyDeptIdsExist(*request.deptIds());

        isQuotaUpdated |= role.updateRoleDepts(*request.deptIds(), updatedBy);
    }

    // 关联关系
    if (role.relationType() != RelationType::All)
    {
        if (ranges::empty(role.roleDepts() | views::filter([](const auto &rd) {
                              return !rd.isDeleted();
                          })))
        {
            throw BusinessException("当relation_type不为0时，dept_ids不能为空");
        }
        vector<int32_t> deptIds =
            role.roleDepts() |
            views::filter([](const auto &rd) { return !rd.isDeleted(); }) |
            views::transform([](const auto &rd) { return rd.deptId(); }) |
            ranges_utils::to<vector>();
        if (role.relationType() == RelationType::Whitelist)
        {
            co_await userVerifier_->verifyUsersWithRoleBelongToDepts(
                *role.roleId(), deptIds);
        }
        else
        {
            co_await userVerifier_->verifyUsersWithRoleNotBelongToDepts(
                *role.roleId(), deptIds);
        }
    }

    if (isQuotaUpdated)
    {
        co_await roleVerifier_->checkQuota(role, oldData);
    }
}

Task<> RoleUpdater::updatePermissions(Role &role,
                                      const int32_t moduleId,
                                      const PermissionUpdateRequest &request,
                                      const int32_t updatedBy) const
{
    assert(role.roleId().has_value());
    if (role.version() != request.version())
    {
        throw BusinessException{"更新期间数据发生变化，更新失败",
                                drogon::k409Conflict};
    }

    // 验证
    co_await moduleVerifier_->verifyModuleExists(moduleId);

    vector<int32_t> actionIds =
        request.permissions() |
        ranges::views::transform(
            [](const PermissionRequest &item) { return item.actionId(); }) |
        ranges_utils::to<vector>();
    co_await moduleVerifier_->verifyActionsMatchModule(moduleId, actionIds);

    // 无数据权限的功能，授权范围静默归一为不限制
    const auto actions =
        co_await moduleRepository_->getActionsByModuleId(moduleId);
    unordered_set<int32_t> noDataPermissionActionIds;
    for (const auto &action : actions)
    {
        if (!action.hasDataPermission())
        {
            noDataPermissionActionIds.insert(
                static_cast<int32_t>(action.actionId()));
        }
    }

    vector<PermissionConfig> permissionConfigs =
        request.permissions() |
        ranges::views::transform([&](const PermissionRequest &item) {
            const Scope scope =
                noDataPermissionActionIds.contains(item.actionId())
                    ? Scope::All
                    : item.scope();
            return PermissionConfig{item.actionId(), item.enabled(), scope};
        }) |
        ranges_utils::to<vector>();

    const auto priorities =
        co_await moduleRepository_->getPrioritiesByModuleId(moduleId);
    vector<PermissionPriority> permissionPriorities =
        priorities |
        ranges::views::transform([](const ActionPriority &priority) {
            return PermissionPriority{static_cast<int32_t>(priority.highId()),
                                      static_cast<int32_t>(priority.lowId())};
        }) |
        ranges_utils::to<vector>();

    // 跨模块前置功能（high_id 不属于当前模块）不在本次提交范围内，
    // 需按角色现有授权状态参与优先级校验
    const unordered_set<int32_t> moduleActionIds =
        actions | ranges::views::transform([](const Action &action) {
            return static_cast<int32_t>(action.actionId());
        }) |
        ranges_utils::to<unordered_set<int32_t>>();
    unordered_set<int32_t> externalHighIdSet;
    for (const auto &priority : priorities)
    {
        const auto highId = static_cast<int32_t>(priority.highId());
        if (!moduleActionIds.contains(highId))
        {
            externalHighIdSet.insert(highId);
        }
    }
    const vector<int32_t> externalHighIds(externalHighIdSet.begin(),
                                          externalHighIdSet.end());
    const auto externalPermissions =
        co_await roleRepository_->getPermissionConfigsByActionIds(
            *role.roleId(), externalHighIds);

    // 更新权限（优先级核心规则在聚合根内校验）
    role.updatePermissions(moduleId,
                           permissionConfigs,
                           permissionPriorities,
                           externalPermissions,
                           updatedBy);

    co_return;
}
