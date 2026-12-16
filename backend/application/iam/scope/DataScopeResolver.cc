#include "DataScopeResolver.h"

#include <string>
#include <unordered_map>

using namespace std;
using namespace drogon;

Task<DataScope> DataScopeResolver::resolve(const AttributesPtr &attr,
                                           string_view code) const
{
    DataScope result;
    result.userId = attr->get<int32_t>("userId");
    // 测试鉴权跳过数据权限
    if (attr->find("testAuth"))
    {
        co_return result;
    }
    result.deptId = attr->get<int32_t>("deptId");
    const auto &permissionScopes =
        attr->get<unordered_map<string, int16_t>>("permissionScopes");
    const auto it = permissionScopes.find(string{code});
    // 缺少该功能权限时按最窄范围兜底（正常已被端点RBAC拦截）
    result.scope = it != permissionScopes.end() ? static_cast<Scope>(it->second)
                                                : Scope::CurrentUser;
    if (result.scope == Scope::CurrentDeptAndChildDepts)
    {
        result.deptIds =
            co_await deptCqrsRepo_->getDeptAndChildIds(result.deptId);
    }
    co_return result;
}

Task<> DataScopeResolver::require(const AttributesPtr &attr,
                                  string_view code,
                                  const int32_t targetDeptId,
                                  const int32_t targetUserId) const
{
    const auto dataScope = co_await resolve(attr, code);
    dataScope.validateAllows(targetDeptId, targetUserId);
}
