#include "RoleController.h"

#include "common/util/ApiResponse.hpp"
#include "common/util/ParamUtils.hpp"
#include <drogon/utils/Utilities.h>
#include <drogon/HttpTypes.h>

using namespace std;
using namespace drogon;

Task<HttpResponsePtr> RoleController::list(const HttpRequestPtr req,
                                           const string name,
                                           const string deptId,
                                           const string page,
                                           const string pageSize) const
{
    const auto &attr = req->getAttributes();
    RoleQueryRequest request{name, deptId, page, pageSize, attr};
    const auto paginated = co_await roleService_->getRoleList(request, attr);
    const auto response = ApiResponse(paginated, attr);
    co_return toResponse(response);
}

Task<HttpResponsePtr> RoleController::createRole(
    const HttpRequestPtr req,
    const RoleCreateRequest request) const
{
    const auto createdBy = req->getAttributes()->get<int32_t>("userId");
    co_await roleService_->createRole(request, createdBy);
    co_return HttpResponse::newHttpResponse(k201Created, CT_NONE);
}

Task<HttpResponsePtr> RoleController::updateRole(
    const HttpRequestPtr req,
    const std::int32_t roleId,
    const RoleUpdateRequest request) const
{
    const auto updatedBy = req->getAttributes()->get<int32_t>("userId");
    co_await roleService_->updateRole(roleId, request, updatedBy);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> RoleController::deleteRole(
    const HttpRequestPtr req,
    const std::int32_t roleId) const
{
    const auto deletedBy = req->getAttributes()->get<int32_t>("userId");

    const auto versionStr = req->getParameter("version");
    if (!isInteger(versionStr))
    {
        LOG_WARN << "删除角色参数校验失败：version 不是整数，roleId=" << roleId;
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
        LOG_WARN << "删除角色参数校验失败：version 超出整数范围，roleId="
                 << roleId;
        throw BusinessException("版本号超出整数范围",
                                drogon::k422UnprocessableEntity);
    }

    co_await roleService_->deleteRole(roleId, version, deletedBy);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> RoleController::getAssignableRoles(
    const HttpRequestPtr /* req */,
    const std::int32_t deptId) const
{
    co_return toResponse(co_await roleService_->getAssignableRoles(deptId));
}

Task<HttpResponsePtr> RoleController::getPermissionList(
    const HttpRequestPtr req,
    const int32_t roleId) const
{
    const auto moduleId = parseQueryParam<int32_t>(req, "module_id");
    if (moduleId <= 0)
    {
        LOG_WARN << "获取角色权限参数校验失败：module_id 缺失或非法，roleId="
                 << roleId;
        throw BusinessException("module_id 缺失或非法",
                                drogon::k422UnprocessableEntity);
    }

    const auto permissions =
        co_await roleService_->getPermissionList(roleId, moduleId);

    co_return toResponse(permissions);
}

drogon::Task<drogon::HttpResponsePtr> RoleController::updatePermissionList(
    const drogon::HttpRequestPtr req,
    const std::int32_t roleId,
    const PermissionUpdateRequest request) const
{
    const auto moduleId = parseQueryParam<int32_t>(req, "module_id");
    if (moduleId <= 0)
    {
        LOG_WARN << "更新角色权限参数校验失败：module_id 缺失或非法，roleId="
                 << roleId;
        throw BusinessException("module_id 缺失或非法",
                                drogon::k422UnprocessableEntity);
    }
    const auto updatedBy = req->getAttributes()->get<int32_t>("userId");

    co_await roleService_->updatePermissionList(roleId,
                                                moduleId,
                                                request,
                                                updatedBy);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}
