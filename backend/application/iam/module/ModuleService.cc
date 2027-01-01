#include "ModuleService.h"

#include "common/exception/BusinessException.h"
#include "common/util/rangesUtils.hpp"
#include <ranges>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_admin;

Task<vector<ModuleResponse>> ModuleService::getModuleTree() const
{
    co_return co_await moduleCqrsRepo_->getModuleTree();
}

Task<> ModuleService::createModule(const ModuleCreateRequest &request,
                                   const std::int32_t createdBy) const
{
    auto module =
        co_await moduleAssembler_->fromCreateRequest(request, createdBy);
    co_await moduleRepository_->save(module);
    LOG_INFO << "模块创建成功：moduleId="
             << (module.moduleId() ? to_string(*module.moduleId()) : "(null)")
             << ", name=" << request.name() << ", parentId="
             << (request.parentId() ? to_string(*request.parentId()) : "(null)")
             << ", createdBy=" << createdBy;
}

Task<> ModuleService::updateModule(const std::int32_t deptId,
                                   const ModuleUpdateRequest &request,
                                   const std::int32_t updatedBy) const
{
    auto module = co_await moduleRepository_->getById(deptId);
    if (!module)
    {
        LOG_WARN << "模块更新失败：不存在的 moduleId=" << deptId;
        throw BusinessException{"指定的模块id不存在"};
    }
    co_await moduleUpdater_->updateModule(*module, request, updatedBy);
    co_await moduleRepository_->save(*module);
    LOG_INFO << "模块更新成功：moduleId=" << deptId
             << ", updatedBy=" << updatedBy;
}

Task<> ModuleService::deleteModule(const int32_t moduleId,
                                   const int32_t version,
                                   const int32_t deletedBy) const
{
    auto module = co_await moduleRepository_->getById(moduleId, true);
    if (!module)
    {
        // 没有数据，无需操作
        LOG_WARN << "模块删除：幂等跳过，moduleId=" << moduleId << " 不存在";
        co_return;
    }
    co_await moduleHandler_->deleteModule(*module, version, deletedBy);
    co_await moduleRepository_->save(*module);
    LOG_INFO << "模块删除成功：moduleId=" << moduleId
             << ", deletedBy=" << deletedBy;
}

Task<> ModuleService::sortModule(const ModuleSortRequest &request,
                                 const int32_t updatedBy) const
{
    vector<Module> sortResult =
        co_await moduleHandler_->sortModule(request.parentId(),
                                            request.moduleIds(),
                                            updatedBy);

    if (sortResult.size() == 0)
    {
        LOG_DEBUG << "模块排序：无可变更数据，parentId="
                  << (request.parentId() ? to_string(*request.parentId())
                                         : "(null)");
        co_return;
    }

    const vector<int32_t> versions =
        // 排序后结果
        sortResult |
        // 取id
        views::transform(
            [](const auto &module) { return *module.moduleId(); }) |
        // 从请求中找到version
        views::transform([&request](const auto &moduleId) {
            return ranges::find_if(request.modules(),
                                   [moduleId](const auto &item) {
                                       return moduleId == item.moduleId;
                                   });
        }) |
        views::transform([](const auto &it) { return it->version; }) |
        ranges_utils::to<vector>();

    for (size_t i = 0; i < sortResult.size(); i++)
    {
        if (versions[i] != sortResult[i].version())
        {
            LOG_WARN << "模块排序乐观锁冲突：parentId="
                     << (request.parentId() ? to_string(*request.parentId())
                                            : "(null)");
            throw BusinessException("更新期间数据发生变化，更新失败");
        }
    }

    co_await moduleRepository_->multiSave(sortResult, versions);
    LOG_INFO << "模块排序成功：parentId="
             << (request.parentId() ? to_string(*request.parentId()) : "(null)")
             << ", count=" << sortResult.size();
}

Task<> ModuleService::updateActions(const std::int32_t moduleId,
                                    const ActionUpdateRequest &request,
                                    const std::int32_t updatedBy) const
{
    auto module = co_await moduleRepository_->getById(moduleId, true);
    if (!module)
    {
        LOG_WARN << "功能更新失败：不存在的 moduleId=" << moduleId;
        throw BusinessException{"指定的模块id不存在"};
    }

    co_await moduleUpdater_->updateActions(*module, request, updatedBy);

    try
    {
        co_await unitOfWork_->execute([&module, this](const Tx &tx) -> Task<> {
            co_await moduleRepository_->save(*module, tx);
            // 跨聚合清理：删除的功能所引用的权限行
            const vector<int32_t> deletedActionIds =
                module->actions() | views::filter([](const Action &action) {
                    return action.changingStatus() == ChangingStatus::DELETED;
                }) |
                views::transform([](const Action &action) {
                    return static_cast<int32_t>(action.actionId());
                }) |
                ranges_utils::to<vector>();
            co_await roleService_->deletePermissionsByActionIds(
                deletedActionIds, tx);
            co_return;
        });
    }
    catch (const DrogonDbException &e)
    {
        LOG_ERROR << e.base().what();
        throw BusinessException("功能更新失败");
    }
    LOG_INFO << "功能更新成功：moduleId=" << moduleId
             << ", updatedBy=" << updatedBy;
}
