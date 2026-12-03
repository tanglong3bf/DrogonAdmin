#pragma once

#include "application/org/user/UserCenterService.h"
#include "application/org/user/dto/ChangePasswordRequest.h"
#include "application/org/user/dto/UserInfoUpdateRequest.h"
#include <drogon/HttpController.h>

class UserCenterController : public drogon::HttpController<UserCenterController>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(UserCenterController::updateBasicInfo,
                  "/user_center/basic_info",
                  drogon::Patch,
                  drogon::Options);
    ADD_METHOD_TO(UserCenterController::changePassword,
                  "/user_center/change_password",
                  drogon::Patch,
                  drogon::Options);
    ADD_METHOD_TO(UserCenterController::uploadAvatar,
                  "/user_center/upload_avatar",
                  drogon::Post,
                  drogon::Options);
    ADD_METHOD_TO(UserCenterController::getCurrentUser,
                  "/user_center/me",
                  drogon::Get,
                  drogon::Options);
    METHOD_LIST_END

    /**
     * @brief 更新用户基础信息
     */
    drogon::Task<drogon::HttpResponsePtr> updateBasicInfo(
        const drogon::HttpRequestPtr req,
        const UserInfoUpdateRequest request) const;

    /**
     * @brief 更新用户密码
     */
    drogon::Task<drogon::HttpResponsePtr> changePassword(
        const drogon::HttpRequestPtr req,
        const ChangePasswordRequest request) const;

    /**
     * @brief 上传用户头像
     */
    drogon::Task<drogon::HttpResponsePtr> uploadAvatar(
        const drogon::HttpRequestPtr req) const;

    /**
     * @brief 获取当前登录用户完整信息
     */
    drogon::Task<drogon::HttpResponsePtr> getCurrentUser(
        const drogon::HttpRequestPtr req) const;

  private:
    UserCenterServicePtr userCenterService_{
        drogon::DrClassMap::getSingleInstance<UserCenterService>()};
};
