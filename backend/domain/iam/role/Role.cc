#include "Role.h"

#include "common/exception/BusinessException.h"
#include "common/util/rangesUtils.hpp"
#include <algorithm>
#include <ranges>
#include <unordered_map>
#include <unordered_set>
#include <cassert>

using namespace std;
using namespace trantor;
using namespace drogon_admin;
using namespace drogon_admin::util;
using namespace drogon_model::drogon_admin_db;

Role::Role(string_view name,
           string_view code,
           const QuotaType quotaType,
           const RelationType relationType)
    : name_{name},
      code_{code},
      quotaType_{quotaType},
      relationType_{relationType},
      version_{0}
{
}

Role::Role(string_view name,
           string_view code,
           const QuotaType quotaType,
           const RelationType relationType,
           const int32_t createdBy)
    : AuditableEntity{createdBy, Date::now(), createdBy, Date::now()},
      name_{name},
      code_{code},
      quotaType_{quotaType},
      relationType_{relationType},
      version_{0}
{
}

Role::Role(const SysRole &model)
    : AuditableEntity(AUDITABLE_INIT_BY_MODEL),
      INIT(roleId_, RoleId),
      INIT(name_, Name),
      INIT(code_, Code),
      OPT_INIT(description_, Description),
      ENUM_INIT(QuotaType, quotaType_, QuotaType),
      OPT_INIT(userQuota_, UserQuota),
      ENUM_INIT(RelationType, relationType_, RelationType),
      INIT(version_, Version)
{
}

Role::operator SysRole() const
{
    SysRole model;
    SET_OPT(roleId_, RoleId);
    SET_VAL(name_, Name);
    SET_VAL(code_, Code);
    if (description_)
    {
        model.setDescription(*description_);
    }
    else
    {
        model.setDescriptionToNull();
    }
    SET_VAL_CAST(int16_t, quotaType_, QuotaType);
    if (userQuota_)
    {
        model.setUserQuota(*userQuota_);
    }
    else
    {
        model.setUserQuotaToNull();
    }
    SET_VAL_CAST(int16_t, relationType_, RelationType);
    SET_VAL(version_, Version);
    SET_OPT(createdBy_, CreatedBy);
    SET_OPT(createdTime_, CreatedTime);
    SET_OPT(updatedBy_, UpdatedBy);
    SET_OPT(updatedTime_, UpdatedTime);
    SET_OPT(deletedBy_, DeletedBy);
    SET_OPT(deletedTime_, DeletedTime);
    return model;
}

void Role::constructOptionalFields(optional<string> description,
                                   optional<int32_t> userQuota,
                                   const optional<vector<int32_t>> &deptIds,
                                   const int32_t createdBy)
{
    if (const auto desc = description)
    {
        description_ = *desc;
    }
    if (quotaType_ != QuotaType::Unlimited)
    {
        userQuota_ = *userQuota;
    }
    if (relationType_ != RelationType::All)
    {
        if (!deptIds || deptIds->size() == 0)
        {
            throw std::runtime_error("请选择关联部门");
        }
        appendDepts(*deptIds, createdBy);
    }
}

void Role::updateBasicInfo(optional<string_view> name,
                           optional<string_view> code,
                           const NullableValue<string_view> &description,
                           int32_t updatedBy)
{
    bool isUpdated = false;
    if (name && name_ != *name)
    {
        name_ = *name;
        isUpdated = true;
    }
    if (code && code_ != *code)
    {
        code_ = *code;
        isUpdated = true;
    }
    if (description && description_ != *description)
    {
        description_ = *description;
        isUpdated = true;
    }
    else if (description.isNull() && description_ != std::nullopt)
    {
        description_ = std::nullopt;
        isUpdated = true;
    }
    if (updatedBy != -1)
    {
        updatedBy_ = updatedBy;
        isUpdated = true;
    }
    if (isUpdated)
    {
        markUpdatedBy(updatedBy);
        markUpdated();
    }
}

bool Role::updateQuota(optional<QuotaType> quotaType,
                       const NullableValue<int32_t> userQuota,
                       const optional<RelationType> relationType,
                       int32_t updatedBy)
{
    bool isUpdated = false;
    if (quotaType && quotaType_ != quotaType)
    {
        quotaType_ = *quotaType;
        isUpdated = true;
    }
    // 更新为新值
    if (userQuota && userQuota_ != *userQuota)
    {
        userQuota_ = *userQuota;
        isUpdated = true;
    }
    // 更新为空
    else if (userQuota.isNull() && userQuota_ != nullopt)
    {
        userQuota_ = nullopt;
        isUpdated = true;
    }
    if (relationType && relationType_ != *relationType)
    {
        relationType_ = *relationType;
        isUpdated = true;
    }
    if (quotaType_ == QuotaType::Unlimited && userQuota_ != nullopt)
    {
        userQuota_ = nullopt;
        isUpdated = true;
    }
    if (relationType_ == RelationType::All && roleDepts_.size() != 0)
    {
        for (auto &dept : roleDepts_)
        {
            const_cast<RoleDept &>(dept).markDeleted();
        }
        isUpdated = true;
    }
    if (quotaType_ != QuotaType::Unlimited && userQuota_ == nullopt)
    {
        throw BusinessException(
            "当quota_type不为unlimited时，user_quota不能为空");
    }
    if (isUpdated)
    {
        markUpdatedBy(updatedBy);
        markUpdated();
    }
    return isUpdated;
}

bool Role::updateRoleDepts(const vector<int32_t> &newDeptIds,
                           const int32_t updatedBy)
{
    bool isUpdated = false;
    unordered_set<int32_t> newDeptSet(newDeptIds.begin(), newDeptIds.end());

    for (auto &rd : roleDepts_)
    {
        if (newDeptSet.find(rd.deptId()) == newDeptSet.end())
        {
            rd.markDeleted();
            isUpdated = true;
        }
    }

    unordered_set<int32_t> existingDeptIds;
    for (const auto &rd : roleDepts_)
    {
        existingDeptIds.insert(rd.deptId());
    }

    for (int32_t deptId : newDeptSet)
    {
        if (existingDeptIds.find(deptId) == existingDeptIds.end())
        {
            RoleDept newRD(deptId, updatedBy);
            newRD.roleId_ = roleId_;
            newRD.markNew();
            roleDepts_.push_back(std::move(newRD));
            isUpdated = true;
        }
    }
    return isUpdated;
}

unordered_map<int32_t, PermissionConfig> Role::validatePermissionsPriority(
    const vector<PermissionConfig> &permissions,
    const vector<PermissionPriority> &priorities,
    const vector<PermissionConfig> &externalPermissions) const
{
    // 未启用时授权范围固定为不限制
    const auto desired =
        permissions | views::transform([](const PermissionConfig &permission) {
            const Scope scope =
                permission.enabled() ? permission.scope() : Scope::All;
            return make_pair(permission.actionId(),
                             PermissionConfig{permission.actionId(),
                                              permission.enabled(),
                                              scope});
        }) |
        ranges_utils::to<unordered_map<int32_t, PermissionConfig>>();

    // 跨模块前置功能不在本次提交范围内，按其在该角色下的现有授权参与校验
    const unordered_map<int32_t, PermissionConfig> external =
        externalPermissions |
        views::transform([](const PermissionConfig &permission) {
            return make_pair(permission.actionId(), permission);
        }) |
        ranges_utils::to<unordered_map<int32_t, PermissionConfig>>();

    const auto findConfig =
        [&desired, &external](int32_t actionId) -> const PermissionConfig * {
        const auto iter = desired.find(actionId);
        if (iter != desired.end())
        {
            return &iter->second;
        }
        const auto extIter = external.find(actionId);
        return extIter != external.end() ? &extIter->second : nullptr;
    };

    const auto isEnabled = [&](int32_t actionId) {
        const auto *config = findConfig(actionId);
        return config != nullptr && config->enabled();
    };

    // 启用下级功能时，必须同时启用其上级功能
    if (ranges::any_of(priorities, [&](const PermissionPriority &priority) {
            return isEnabled(priority.lowId()) && !isEnabled(priority.highId());
        }))
    {
        throw BusinessException("启用下级功能前必须启用其上级功能",
                                drogon::k409Conflict);
    }

    // 计算每个功能受所有上级约束后允许的最宽授权范围
    unordered_map<int32_t, Scope> widestAllowed;
    for (size_t round = 0; round < priorities.size(); ++round)
    {
        bool changed = false;
        for (const auto &priority : priorities)
        {
            const auto *highConfig = findConfig(priority.highId());
            const Scope highScope =
                highConfig != nullptr ? highConfig->scope() : Scope::All;
            const Scope candidate =
                max(highScope, widestAllowed[priority.highId()]);
            auto &allowed = widestAllowed[priority.lowId()];
            if (allowed < candidate)
            {
                allowed = candidate;
                changed = true;
            }
        }
        if (!changed)
        {
            break;
        }
    }

    // 下级功能的授权范围不能宽于上级功能
    if (ranges::any_of(desired, [&](const auto &item) {
            const auto &[actionId, permission] = item;
            const auto iter = widestAllowed.find(actionId);
            return permission.enabled() && iter != widestAllowed.end() &&
                   permission.scope() < iter->second;
        }))
    {
        throw BusinessException("下级功能的授权范围不能宽于上级功能",
                                drogon::k409Conflict);
    }

    return desired;
}

bool Role::updatePermissions(
    const int32_t moduleId,
    const vector<PermissionConfig> &permissions,
    const vector<PermissionPriority> &priorities,
    const vector<PermissionConfig> &externalPermissions,
    const int32_t updatedBy)
{
    assert(roleId_.has_value());

    const auto desired = validatePermissionsPriority(permissions,
                                                     priorities,
                                                     externalPermissions);

    // 差量对齐：删除多余、更新已有
    bool isUpdated = false;
    auto modulePermissions =
        permissions_ | views::filter([moduleId](const Permission &permission) {
            return permission.moduleId() == moduleId;
        });
    for (auto &permission : modulePermissions)
    {
        const auto iter = desired.find(permission.actionId());
        if (iter == desired.end())
        {
            permission.markDeleted();
            isUpdated = true;
            continue;
        }
        permission.updateInfo(iter->second.enabled(),
                              iter->second.scope(),
                              updatedBy);
        isUpdated |= permission.isUpdated();
    }

    // 新增缺少的权限
    const auto existingActionIds =
        modulePermissions | views::transform([](const Permission &permission) {
            return permission.actionId();
        }) |
        ranges_utils::to<unordered_set>();
    for (const auto &[actionId, permission] : desired)
    {
        if (existingActionIds.contains(actionId))
        {
            continue;
        }
        permissions_.emplace_back(Permission(*roleId_,
                                             moduleId,
                                             actionId,
                                             permission.enabled(),
                                             permission.scope(),
                                             updatedBy));
        isUpdated = true;
    }

    if (isUpdated)
    {
        markUpdatedBy(updatedBy);
        markUpdated();
    }
    return isUpdated;
}

void Role::remove(int32_t deletedBy)
{
    markDeletedBy(deletedBy);
    markDeleted();
    for (auto &roleDept : roleDepts_)
    {
        roleDept.markDeleted();
    }
}

void Role::appendDepts(const std::vector<int32_t> &newDeptIds,
                       const int32_t createdBy)
{
    const auto newDepts =
        newDeptIds | views::transform([createdBy, this](const int32_t roleId) {
            RoleDept rd{roleId, createdBy};
            rd.roleId_ = roleId_;
            rd.markNew();
            return rd;
        }) |
        ranges_utils::to<vector>();

    roleDepts_.insert(roleDepts_.end(), newDepts.begin(), newDepts.end());
}

void Role::replaceDepts(const std::vector<int32_t> &deptIds,
                        const int32_t updatedBy)
{
    unordered_set<int32_t> newDeptSet(deptIds.begin(), deptIds.end());

    // 标记删除
    for (auto &rd : roleDepts_)
    {
        if (newDeptSet.find(rd.deptId()) == newDeptSet.end())
        {
            rd.markDeleted();
        }
    }

    // 准备已存在的角色id
    unordered_set<int32_t> existingDeptIds;
    for (const auto &rd : roleDepts_)
    {
        existingDeptIds.insert(rd.deptId());
    }

    for (int32_t roleId : deptIds)
    {
        // 没有在已拥有的部门id列表寻找到
        if (existingDeptIds.find(roleId) == existingDeptIds.end())
        {
            // 新增
            RoleDept newUR(roleId, updatedBy);
            newUR.roleId_ = roleId_;
            newUR.markNew();
            roleDepts_.push_back(std::move(newUR));
        }
    }
}

void Role::restoreDepts(const std::vector<SysRoleDept> &sysRoleDepts)
{
    roleDepts_ =
        sysRoleDepts |
        views::transform([](const SysRoleDept &rd) { return RoleDept{rd}; }) |
        ranges_utils::to<vector>();
}

void Role::restorePermissions(const std::vector<SysPermission> &sysPermissions)
{
    permissions_ =
        sysPermissions |
        views::transform([](const SysPermission &p) { return Permission{p}; }) |
        ranges_utils::to<vector>();
}
