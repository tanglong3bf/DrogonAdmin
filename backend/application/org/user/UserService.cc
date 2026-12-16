#include "UserService.h"

#include "common/exception/BusinessException.h"
#include <drogon/orm/Exception.h>

using namespace std;
using namespace drogon;

Task<PaginatedResponse<UserResponse>> UserService::getUserList(
    const UserQueryRequest &request,
    const DataScope &dataScope,
    const AttributesPtr &attr) const
{
    co_return co_await userCqrsRepo_->getUserPage(request, dataScope, attr);
}

Task<> UserService::createUser(const UserCreateRequest &request,
                               const int32_t createdBy) const
{
    auto user = co_await userAssembler_->fromCreateRequest(request, createdBy);
    co_await userRepository_->save(user);
    LOG_INFO << "用户创建成功：userId="
             << (user.userId() ? to_string(*user.userId()) : "(null)")
             << ", username=" << request.username()
             << ", createdBy=" << createdBy;
}

Task<> UserService::updateUser(const std::int32_t userId,
                               const UserUpdateRequest &request,
                               const int32_t updatedBy,
                               const DataScope &dataScope) const
{
    LOG_DEBUG << "更新用户，userId=" << userId << ", updatedBy=" << updatedBy;
    auto user = co_await userRepository_->getById(userId, true);
    if (user == nullopt)
    {
        LOG_WARN << "用户更新失败：不存在的 userId=" << userId;
        throw BusinessException("用户不存在");
    }
    dataScope.validateAllows(user->deptId(), *user->userId());
    // 变更部门时，新部门也必须在允许范围内
    if (request.deptId() && request.deptId() != user->deptId())
    {
        dataScope.validateAllows(*request.deptId(), *user->userId());
    }
    co_await userUpdater_->updateUser(*user, request, updatedBy);
    co_await userRepository_->save(*user);
    LOG_INFO << "用户更新成功：userId=" << userId
             << ", updatedBy=" << updatedBy;
}

Task<> UserService::deleteUser(int32_t userId,
                               int32_t version,
                               int32_t deletedBy,
                               const DataScope &dataScope) const
{
    if (userId == 1)
    {
        LOG_WARN << "用户删除被拒绝：userId=1 不允许删除";
        throw BusinessException("id为1的用户不可以被删除");
    }
    auto user = co_await userRepository_->getById(userId, true);
    if (user == nullopt)
    {
        LOG_WARN << "用户删除：幂等跳过，userId=" << userId << " 不存在";
        co_return;
    }
    // 数据越界先于乐观锁校验返回403
    dataScope.validateAllows(user->deptId(), *user->userId());
    if (user->version() != version)
    {
        LOG_WARN << "用户删除乐观锁冲突：userId=" << userId;
        throw BusinessException("删除期间数据发生变化，删除失败");
    }
    user->remove(deletedBy);
    co_await userRepository_->save(*user);
    LOG_INFO << "用户删除成功：userId=" << userId
             << ", deletedBy=" << deletedBy;
}
