#include "UserController.h"

#include "common/util/ApiResponse.hpp"
#include "common/util/ParamUtils.hpp"

using namespace std;
using namespace drogon;

Task<HttpResponsePtr> UserController::list(const HttpRequestPtr req,
                                           const string username,
                                           const string nickname,
                                           const string sex,
                                           const string deptId,
                                           const string phoneNumber,
                                           const string email,
                                           const string status,
                                           const string page,
                                           const string pageSize) const
{
    const auto &attr = req->getAttributes();
    UserQueryRequest request{username,
                             nickname,
                             sex,
                             deptId,
                             phoneNumber,
                             email,
                             status,
                             page,
                             pageSize,
                             attr};
    const auto paginated = co_await userService_->getUserList(request, attr);
    const auto response = ApiResponse{paginated, attr};
    co_return toResponse(response);
}

Task<HttpResponsePtr> UserController::createUser(
    const HttpRequestPtr req,
    const UserCreateRequest request) const
{
    const auto createdBy = req->getAttributes()->get<int32_t>("userId");
    co_await userService_->createUser(request, createdBy);
    co_return HttpResponse::newHttpResponse(k201Created, CT_NONE);
}

Task<HttpResponsePtr> UserController::updateUser(
    const HttpRequestPtr req,
    const std::int32_t userId,
    const UserUpdateRequest request) const
{
    const auto updatedBy = req->getAttributes()->get<int32_t>("userId");
    co_await userService_->updateUser(userId, request, updatedBy);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> UserController::deleteUser(
    const HttpRequestPtr req,
    const std::int32_t userId) const
{
    const auto deletedBy = req->getAttributes()->get<int32_t>("userId");

    const auto versionStr = req->getParameter("version");
    if (!isInteger(versionStr))
    {
        LOG_WARN << "删除用户参数校验失败：version 不是整数，userId=" << userId;
        throw BusinessException("版本号必须为整数",
                                drogon::k422UnprocessableEntity);
    }
    int32_t version;
    try
    {
        version = stoi(versionStr);
    }
    catch (const std::out_of_range &)
    {
        LOG_WARN << "删除用户参数校验失败：version 超出整数范围，userId="
                 << userId;
        throw BusinessException("版本号超出整数范围",
                                drogon::k422UnprocessableEntity);
    }

    co_await userService_->deleteUser(userId, version, deletedBy);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}
