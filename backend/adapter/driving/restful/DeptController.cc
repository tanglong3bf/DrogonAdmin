#include "DeptController.h"

#include "common/util/ParamUtils.hpp"

using namespace drogon;

Task<HttpResponsePtr> DeptController::getDeptTree(
    const HttpRequestPtr req) const
{
    const auto dataScope =
        co_await dataScopeResolver_->resolve(req->getAttributes(),
                                             "dept:query");
    const auto tree = co_await deptService_->getDeptTree(dataScope);
    co_return toResponse(tree);
}

Task<HttpResponsePtr> DeptController::createDept(
    const HttpRequestPtr req,
    const DeptCreateRequest request) const
{
    const auto createdBy = req->getAttributes()->get<int32_t>("userId");
    // 新部门尚无id，targetUserId传0；根部门(parentId为空)仅All范围可建
    co_await dataScopeResolver_->require(req->getAttributes(),
                                         "dept:create",
                                         request.parentId().value_or(0),
                                         0);
    co_await deptService_->createDept(request, createdBy);
    co_return HttpResponse::newHttpResponse(k201Created, CT_NONE);
}

Task<HttpResponsePtr> DeptController::updateDept(
    const HttpRequestPtr req,
    const int32_t deptId,
    const DeptUpdateRequest request) const
{
    const auto updatedBy = req->getAttributes()->get<int32_t>("userId");
    const auto dataScope =
        co_await dataScopeResolver_->resolve(req->getAttributes(),
                                             "dept:update");
    co_await deptService_->updateDept(deptId, request, updatedBy, dataScope);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> DeptController::deleteDept(const HttpRequestPtr req,
                                                 const int32_t deptId) const
{
    const auto deletedBy = req->getAttributes()->get<int32_t>("userId");
    const auto dataScope =
        co_await dataScopeResolver_->resolve(req->getAttributes(),
                                             "dept:delete");

    const auto versionStr = req->getParameter("version");
    if (!isInteger(versionStr))
    {
        LOG_WARN << "删除部门参数校验失败：version 不是整数，deptId=" << deptId;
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
        LOG_WARN << "删除部门参数校验失败：version 超出整数范围，deptId="
                 << deptId;
        throw BusinessException("版本号超出整数范围",
                                drogon::k422UnprocessableEntity);
    }

    co_await deptService_->deleteDept(deptId, version, deletedBy, dataScope);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> DeptController::sortDept(
    const HttpRequestPtr req,
    const DeptSortRequest request) const
{
    const auto updatedBy = req->getAttributes()->get<int32_t>("userId");
    const auto dataScope =
        co_await dataScopeResolver_->resolve(req->getAttributes(), "dept:sort");
    co_await deptService_->sortDept(request, updatedBy, dataScope);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> DeptController::invalidateDeptCache(
    const HttpRequestPtr /*req*/) const
{
    deptService_->invalidateCache();
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}
