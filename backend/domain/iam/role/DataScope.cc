#include "DataScope.h"

#include "common/exception/BusinessException.h"
#include <drogon/HttpTypes.h>
#include <algorithm>
#include <string>

using namespace std;

void DataScope::validateAllows(std::int32_t targetDeptId,
                               std::int32_t targetUserId) const
{
    bool allows = false;
    switch (scope)
    {
        case Scope::All:
            allows = true;
            break;
        case Scope::CurrentDeptAndChildDepts:
            allows = std::ranges::find(deptIds, targetDeptId) != deptIds.end();
            break;
        case Scope::CurrentDept:
            allows = targetDeptId == deptId;
            break;
        case Scope::CurrentUser:
            allows = targetUserId == userId;
            break;
    }
    if (!allows)
    {
        LOG_WARN << "数据越界被拒绝：targetDeptId=" << targetDeptId
                 << ", targetUserId=" << targetUserId;
        throw BusinessException{"数据权限不足，无权操作该数据",
                                drogon::k403Forbidden};
    }
}
