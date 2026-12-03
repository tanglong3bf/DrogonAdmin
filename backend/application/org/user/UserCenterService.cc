#include "UserCenterService.h"

using namespace std;
using namespace drogon;

Task<> UserCenterService::updateBasicInfo(
    const int32_t userId,
    const UserInfoUpdateRequest &request) const
{
    auto user = co_await userRepository_->getById(userId, true);
    if (!user)
    {
        LOG_WARN << "更新基本信息失败：不存在的 userId=" << userId;
        throw BusinessException("用户不存在");
    }
    if (user->version() != request.version())
    {
        LOG_WARN << "更新基本信息乐观锁冲突：userId=" << userId;
        throw BusinessException("更新期间数据发生变化，更新失败");
    }

    const bool isUpdated = user->updateBasicInfo(request.nickname(),
                                                 request.sex(),
                                                 request.phoneNumber(),
                                                 request.email());
    if (isUpdated)
    {
        co_await userRepository_->save(*user);
        LOG_INFO << "更新基本信息成功：userId=" << userId;
    }
    else
    {
        LOG_INFO << "更新基本信息：无变更，userId=" << userId;
    }
}

Task<> UserCenterService::changePassword(
    const int32_t userId,
    const ChangePasswordRequest &request) const
{
    auto user = co_await userRepository_->getById(userId, true);
    if (!user)
    {
        LOG_WARN << "修改密码失败：不存在的 userId=" << userId;
        throw BusinessException("用户不存在");
    }
    if (user->version() != request.version())
    {
        LOG_WARN << "修改密码乐观锁冲突：userId=" << userId;
        throw BusinessException("更新期间数据发生变化，更新失败");
    }
    user->updatePassword(request.oldPassword(), request.newPassword());
    co_await userRepository_->updatePassword(*user);
    LOG_INFO << "修改密码成功：userId=" << userId;
}

Task<UploadAvatarResponse> UserCenterService::uploadAvatar(
    const int32_t userId,
    const AvatarFileData &fileData,
    const int32_t version) const
{
    auto user = co_await userRepository_->getById(userId);
    if (!user)
    {
        LOG_WARN << "上传头像失败：不存在的 userId=" << userId;
        throw BusinessException("用户不存在");
    }
    if (user->version() != version)
    {
        LOG_WARN << "上传头像乐观锁冲突：userId=" << userId;
        throw BusinessException("更新期间数据发生变化，更新失败");
    }
    const auto avatarFileName = avatarStorage_->saveAvatar(fileData.content,
                                                           fileData.extension,
                                                           fileData.md5);
    const auto &config = app().getCustomConfig();
    const string imgPrefix = config.get("img_prefix", "/uploads").asString();
    user->setAvatar(imgPrefix + '/' + avatarFileName);
    co_await userRepository_->save(*user);
    LOG_INFO << "上传头像成功：userId=" << userId
             << ", fileName=" << avatarFileName;
    co_return UploadAvatarResponse{imgPrefix + '/' + avatarFileName};
}

Task<UserResponse> UserCenterService::getCurrentUser(
    const int32_t userId) const
{
    auto user = co_await userRepository_->getById(userId, true);
    if (!user)
    {
        LOG_WARN << "获取当前用户失败：不存在的 userId=" << userId;
        throw BusinessException("用户不存在");
    }
    co_return UserResponse{*user};
}
