#include "PermissionConfig.h"

#include <cassert>

PermissionConfig::PermissionConfig(std::int32_t actionId,
                                   bool enabled,
                                   Scope scope)
    : actionId_{actionId}, enabled_{enabled}, scope_{scope}
{
    assert(actionId > 0);
    assert(scope >= Scope::All && scope <= Scope::CurrentUser);
}

PermissionPriority::PermissionPriority(std::int32_t highId, std::int32_t lowId)
    : highId_{highId}, lowId_{lowId}
{
    assert(highId > 0);
    assert(lowId > 0);
}
