#include "DeptService.h"

#include "DeptSortRequest.h"
#include "common/exception/BusinessException.h"
#include "common/util/rangesUtils.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Exception.h>
#include <drogon/utils/coroutine.h>
#include <ranges>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_admin;

Task<vector<DeptResponse>> DeptService::getDeptTree(
    const DataScope &dataScope) const
{
    co_return co_await deptCqrsRepo_->getDeptTree(dataScope);
}

Task<> DeptService::createDept(const DeptCreateRequest &request,
                               const std::int32_t createdBy) const
{
    auto dept = co_await deptAssembler_->fromCreateRequest(request, createdBy);
    co_await deptRepository_->save(dept);
    deptCqrsRepo_->invalidateCache();
    LOG_INFO << "部门创建成功：deptId=" << dept.deptId().value_or(0)
             << ", name=" << request.name() << ", parentId="
             << (request.parentId() ? to_string(*request.parentId()) : "(null)")
             << ", createdBy=" << createdBy;
}

Task<> DeptService::updateDept(const std::int32_t deptId,
                               const DeptUpdateRequest &request,
                               const std::int32_t updatedBy,
                               const DataScope &dataScope) const
{
    auto dept = co_await deptRepository_->getById(deptId);
    if (!dept)
    {
        LOG_WARN << "部门更新失败：不存在的 deptId=" << deptId;
        throw BusinessException{"指定的部门id不存在"};
    }
    dataScope.validateAllows(deptId, 0);
    co_await deptHandler_->updateDept(*dept,
                                      string(request.name()),
                                      request.version(),
                                      updatedBy);
    co_await deptRepository_->save(*dept);
    deptCqrsRepo_->invalidateCache();
    LOG_INFO << "部门更新成功：deptId=" << deptId
             << ", updatedBy=" << updatedBy;
}

Task<> DeptService::deleteDept(const std::int32_t deptId,
                               const std::int32_t version,
                               const std::int32_t deletedBy,
                               const DataScope &dataScope) const
{
    auto dept = co_await deptRepository_->getById(deptId);
    if (!dept)
    {
        // 没有数据，无需操作
        LOG_WARN << "部门删除：幂等跳过，deptId=" << deptId << " 不存在";
        co_return;
    }
    dataScope.validateAllows(deptId, 0);

    co_await deptHandler_->deleteDept(*dept, version, deletedBy);

    try
    {
        co_await unitOfWork_->execute(
            [&dept, deptId, deletedBy, this](const Tx &tx) -> Task<> {
                co_await deptRepository_->save(*dept, tx);
                // 跨聚合删除关联数据
                co_await roleService_->deleteExcludingDept(deptId, tx);
                LOG_INFO << "部门删除成功：deptId=" << deptId
                         << ", deletedBy=" << deletedBy;
                co_return;
            });
    }
    catch (const DrogonDbException &e)
    {
        LOG_ERROR << e.base().what();
        throw BusinessException("部门删除失败");
    }
    // 事务提交后失效部门缓存
    deptCqrsRepo_->invalidateCache();
}

Task<> DeptService::sortDept(const DeptSortRequest &request,
                             const int32_t updatedBy,
                             const DataScope &dataScope) const
{
    // 被排序的每个部门都必须在允许范围内
    for (const auto deptId : request.deptIds())
    {
        dataScope.validateAllows(deptId, 0);
    }

    vector<Dept> sortResult =
        co_await deptHandler_->sortDept(request.parentId(),
                                        request.deptIds(),
                                        updatedBy);

    if (sortResult.size() == 0)
    {
        co_return;
    }

    const vector<int32_t> versions =
        // 排序后结果
        sortResult |
        // 取id
        views::transform([](const auto &dept) { return *dept.deptId(); }) |
        // 从请求中找到version
        views::transform([&request](const auto &deptId) {
            return ranges::find_if(request.depts(), [deptId](const auto &item) {
                return deptId == item.deptId;
            });
        }) |
        views::transform([](const auto &it) { return it->version; }) |
        ranges_utils::to<vector>();

    for (size_t i = 0; i < sortResult.size(); i++)
    {
        if (versions[i] != sortResult[i].version())
        {
            LOG_WARN << "部门排序乐观锁冲突：parentId="
                     << (request.parentId() ? to_string(*request.parentId())
                                            : "(null)");
            throw BusinessException("更新期间数据发生变化，更新失败");
        }
    }

    co_await deptRepository_->multiSave(sortResult, versions);
    deptCqrsRepo_->invalidateCache();
    LOG_INFO << "部门排序成功：parentId="
             << (request.parentId() ? to_string(*request.parentId()) : "(null)")
             << ", count=" << sortResult.size();
}

void DeptService::invalidateCache() const
{
    deptCqrsRepo_->invalidateCache();
}
