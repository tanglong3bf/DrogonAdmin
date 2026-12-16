#include "Permission.h"

using namespace std;
using namespace trantor;

Permission::Permission(const int32_t roleId,
                       const int32_t moduleId,
                       const int32_t actionId,
                       const bool enabled,
                       const Scope scope)
    : roleId_{roleId},
      moduleId_{moduleId},
      actionId_{actionId},
      enabled_{enabled},
      scope_{scope}
{
}

Permission::Permission(const int32_t roleId,
                       const int32_t moduleId,
                       const int32_t actionId,
                       const bool enabled,
                       const Scope scope,
                       const int32_t createdBy)
    : AuditableEntity{AUDITABLE_INIT},
      roleId_{roleId},
      moduleId_{moduleId},
      actionId_{actionId},
      enabled_{enabled},
      scope_{scope}
{
    markNew();
}

Permission::Permission(const SysPermission &model)
    : AuditableEntity{model.getValueOfCreatedBy(),
                      model.getValueOfCreatedTime(),
                      model.getValueOfUpdatedBy(),
                      model.getValueOfUpdatedTime()},
      roleId_{model.getValueOfRoleId()},
      moduleId_{model.getValueOfModuleId()},
      actionId_{model.getValueOfActionId()},
      enabled_{model.getValueOfEnabled() != 0},
      scope_{static_cast<Scope>(model.getValueOfScope())}
{
}

Permission::operator SysPermission() const
{
    SysPermission model;
    SET_VAL(roleId_, RoleId);
    SET_VAL(moduleId_, ModuleId);
    SET_VAL(actionId_, ActionId);
    SET_VAL_CAST(short, enabled_ ? 1 : 0, Enabled);
    SET_VAL_CAST(short, scope_, Scope);
    SET_OPT(createdBy(), CreatedBy);
    SET_OPT(createdTime(), CreatedTime);
    SET_OPT(updatedBy(), UpdatedBy);
    SET_OPT(updatedTime(), UpdatedTime);
    return model;
}

void Permission::updateInfo(const bool enabled,
                            const Scope scope,
                            const int32_t updatedBy)
{
    bool isUpdated = false;
    if (enabled_ != enabled)
    {
        enabled_ = enabled;
        isUpdated = true;
    }
    if (scope_ != scope)
    {
        scope_ = scope;
        isUpdated = true;
    }
    if (isUpdated)
    {
        markUpdatedBy(updatedBy);
        markUpdated();
    }
}
