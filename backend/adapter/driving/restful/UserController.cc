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
    ResponseHints hints;
    UserQueryRequest request{username,
                             nickname,
                             sex,
                             deptId,
                             phoneNumber,
                             email,
                             status,
                             page,
                             pageSize,
                             hints};
    const auto dataScope =
        co_await dataScopeResolver_->resolve(attr, "user:query");
    const auto paginated =
        co_await userService_->getUserList(request, dataScope, hints);
    const auto response = ApiResponse{paginated, hints};
    co_return toResponse(response);
}

Task<HttpResponsePtr> UserController::createUser(
    const HttpRequestPtr req,
    const UserCreateRequest request) const
{
    const auto &attr = req->getAttributes();
    const auto createdBy = attr->get<int32_t>("userId");
    // 新用户尚无id，传0；本人scope下自然禁止创建
    co_await dataScopeResolver_->require(attr,
                                         "user:create",
                                         request.deptId(),
                                         0);
    co_await userService_->createUser(request, createdBy);
    co_return HttpResponse::newHttpResponse(k201Created, CT_NONE);
}

Task<HttpResponsePtr> UserController::updateUser(
    const HttpRequestPtr req,
    const std::int32_t userId,
    const UserUpdateRequest request) const
{
    const auto &attr = req->getAttributes();
    const auto updatedBy = attr->get<int32_t>("userId");
    const auto dataScope =
        co_await dataScopeResolver_->resolve(attr, "user:update");
    co_await userService_->updateUser(userId, request, updatedBy, dataScope);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> UserController::deleteUser(
    const HttpRequestPtr req,
    const std::int32_t userId) const
{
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

    const auto &attr = req->getAttributes();
    const auto deletedBy = attr->get<int32_t>("userId");
    const auto dataScope =
        co_await dataScopeResolver_->resolve(attr, "user:delete");

    co_await userService_->deleteUser(userId, version, deletedBy, dataScope);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}
