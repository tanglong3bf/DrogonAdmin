#include "UserVerifier.h"

#include "common/exception/BusinessException.h"

using namespace std;
using namespace drogon;

Task<> UserVerifier::verifyNoUserInDept(const int32_t deptId) const
{
    const auto count = co_await userRepository_->countByDept(deptId);
    if (count > 0)
    {
        LOG_WARN << "用户校验失败：指定部门包含用户，deptId=" << deptId;
        throw BusinessException("指定部门包含用户", drogon::k409Conflict);
    }
}

Task<> UserVerifier::verifyRoleNotUsed(const int32_t roleId) const
{
    const auto count = co_await userRepository_->countByRole(roleId);
    if (count > 0)
    {
        LOG_WARN << "用户校验失败：指定角色被用户使用，roleId=" << roleId;
        throw BusinessException("指定角色被用户使用", drogon::k409Conflict);
    }
}

Task<> UserVerifier::verifyUsernameNotDuplicated(const string &username) const
{
    const auto count = co_await userRepository_->countByUsername(username);
    if (count > 0)
    {
        LOG_WARN << "用户校验失败：指定用户名已被使用，username=" << username;
        throw BusinessException("指定用户名已被使用", drogon::k409Conflict);
    }
}

Task<> UserVerifier::verifyNicknameNotDuplicated(const string &nickname) const
{
    const auto count = co_await userRepository_->countByNickname(nickname);
    if (count > 0)
    {
        LOG_WARN << "用户校验失败：指定昵称已被使用，nickname=" << nickname;
        throw BusinessException("指定昵称已被使用", drogon::k409Conflict);
    }
}

Task<> UserVerifier::verifyUsersWithRoleBelongToDepts(
    const std::int32_t roleId,
    const std::vector<int32_t> deptIds) const
{
    const auto count =
        co_await userRepository_->countByRoleNotInDepts(roleId, deptIds);
    if (count > 0)
    {
        LOG_WARN
            << "用户校验失败：存在分配了指定角色但不属于指定部门的用户，roleId="
            << roleId << ", deptIds 数量=" << deptIds.size();
        throw BusinessException("存在分配了指定角色但不属于指定部门的用户",
                                drogon::k409Conflict);
    }
}

Task<> UserVerifier::verifyUsersWithRoleNotBelongToDepts(
    const std::int32_t roleId,
    const std::vector<int32_t> deptIds) const
{
    const auto count =
        co_await userRepository_->countByRoleInDepts(roleId, deptIds);
    if (count > 0)
    {
        LOG_WARN
            << "用户校验失败：存在分配了指定角色但属于指定部门的用户，roleId="
            << roleId << ", deptIds 数量=" << deptIds.size();
        throw BusinessException("存在分配了指定角色但属于指定部门的用户",
                                drogon::k409Conflict);
    }
}
