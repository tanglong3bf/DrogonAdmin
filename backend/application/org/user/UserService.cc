#include "UserService.h"

#include "common/exception/BusinessException.h"
#include <drogon/orm/Exception.h>

using namespace std;
using namespace drogon;

Task<PaginatedResponse<UserResponse>> UserService::getUserList(
    const UserQueryRequest &request,
    const AttributesPtr &attr) const
{
    const size_t count = co_await userCqrsRepo_->countByQueryReq(request);
    if (count == 0)
    {
        co_return PaginatedResponse<UserResponse>{1, request.pageSize(), 0, {}};
    }

    const size_t maxPage =
        (count + request.pageSize() - 1) / request.pageSize();
    const auto list =
        co_await userCqrsRepo_->getUserList(request, maxPage, attr);

    co_return PaginatedResponse<UserResponse>{maxPage < request.page()
                                                  ? maxPage
                                                  : request.page(),
                                              request.pageSize(),
                                              count,
                                              list};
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
                               const int32_t updatedBy) const
{
    LOG_DEBUG << "更新用户，userId=" << userId << ", updatedBy=" << updatedBy;
    auto user = co_await userRepository_->getById(userId, true);
    if (user == nullopt)
    {
        LOG_WARN << "用户更新失败：不存在的 userId=" << userId;
        throw BusinessException("用户不存在");
    }
    co_await userUpdater_->updateUser(*user, request, updatedBy);
    co_await userRepository_->save(*user);
    LOG_INFO << "用户更新成功：userId=" << userId
             << ", updatedBy=" << updatedBy;
}

Task<> UserService::deleteUser(int32_t userId,
                               int32_t version,
                               int32_t deletedBy) const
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
