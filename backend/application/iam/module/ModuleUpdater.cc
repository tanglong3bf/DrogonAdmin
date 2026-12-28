#include "ModuleUpdater.h"

#include "domain/iam/module/Action.h"
#include "domain/iam/module/ActionPriority.h"
#include "common/exception/BusinessException.h"
#include "common/util/rangesUtils.hpp"
#include <ranges>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cstdint>

using namespace std;
using namespace drogon;
using namespace drogon_admin;

Task<> ModuleUpdater::updateModule(Module &module,
                                   const ModuleUpdateRequest &request,
                                   const int32_t updatedBy)
{
    assert(module.moduleId() != nullopt);

    // 校验
    if (module.version() != request.version())
    {
        throw BusinessException{"更新期间数据发生变化，更新失败"};
    }
    if (request.name() && request.name() != module.name())
    {
        co_await moduleVerifier_->verifyModuleNameNotDuplicated(
            *request.name(), module.parentId());
    }

    // 更新
    module.updateBasicInfo(request.name(), request.description(), updatedBy);

    co_return;
}

Task<> ModuleUpdater::updateActions(Module &module,
                                    const ActionUpdateRequest &request,
                                    const int32_t updatedBy)
{
    assert(module.moduleId() != nullopt);

    // 校验
    if (module.version() != request.version())
    {
        throw BusinessException{"更新期间数据发生变化，更新失败"};
    }
    // 全部的code
    auto codes = request.actions() | views::transform(&ActionRequest::code) |
                 ranges_utils::to<vector>();
    // 已有id（小于INT32_MAX的为数据库中的既有记录）
    const vector<int32_t> existingActionIds =
        request.actions() | views::filter([](const ActionRequest &a) {
            return a.actionId() < INT32_MAX;
        }) |
        views::transform([](const ActionRequest &a) {
            return static_cast<int32_t>(a.actionId());
        }) |
        ranges_utils::to<vector>();
    co_await moduleVerifier_->verifyActionCodesNotDuplicated(existingActionIds,
                                                             codes);

    if (existingActionIds.size() > 0)
    {
        co_await moduleVerifier_->verifyActionsBelongsToModule(
            *module.moduleId(), existingActionIds);
    }

    // 本次将被删除的功能：菜单引用、跨模块前置引用均需拦截
    const unordered_set<int64_t> keptActionIds =
        request.actions() |
        views::transform([](const ActionRequest &a) { return a.actionId(); }) |
        ranges_utils::to<unordered_set<int64_t>>();
    vector<int32_t> deletedActionIds;
    for (const Action &a : module.actions())
    {
        if (!keptActionIds.contains(static_cast<int64_t>(a.actionId())))
        {
            deletedActionIds.emplace_back(a.actionId());
        }
    }
    if (deletedActionIds.size() > 0)
    {
        co_await menuVerifier_->verifyActionNotUsed(deletedActionIds);
        co_await moduleVerifier_->verifyActionsNotReferencedAsDependency(
            *module.moduleId(), deletedActionIds);
    }

    // 连线统一转为 (high_id, low_id) 对，后续校验与存储均复用
    const auto toPair = [](const PriorityRequest &p) {
        return make_pair(p.highId(), p.lowId());
    };
    const vector<pair<int64_t, int64_t>> priorityLinks =
        request.priorities() | views::transform(toPair) |
        ranges_utils::to<vector>();
    const vector<pair<int64_t, int64_t>> dependencyLinks =
        request.dependencyPriorities() | views::transform(toPair) |
        ranges_utils::to<vector>();

    // 跨模块前置依赖校验
    if (request.dependencyActionIds().size() > 0)
    {
        unordered_map<int64_t, bool> lowDataPermissions;
        for (const auto &a : request.actions())
        {
            lowDataPermissions[a.actionId()] = a.hasDataPermission();
        }
        co_await moduleVerifier_->verifyDependencyActions(
            *module.moduleId(),
            request.dependencyActionIds(),
            dependencyLinks,
            lowDataPermissions);

        // 环检测：本次提交的全部依赖边（本模块优先级 + 跨模块连线）
        vector<pair<int64_t, int64_t>> allLinks = priorityLinks;
        allLinks.insert(allLinks.end(),
                        dependencyLinks.begin(),
                        dependencyLinks.end());
        co_await moduleVerifier_->verifyDependencyNoCycle(*module.moduleId(),
                                                          allLinks,
                                                          dependencyLinks);
    }

    // 存储ID到Action对象的映射
    unordered_map<int64_t, const Action *> newActionsMapping;
    const auto newActions = request.actions() |
                            views::transform([&module](const ActionRequest &a) {
                                return Action{a.actionId(),
                                              a.name(),
                                              a.code(),
                                              a.sortNum(),
                                              a.hasDataPermission(),
                                              *module.moduleId()};
                            }) |
                            ranges_utils::to<vector>();
    for (const Action &a : newActions)
    {
        newActionsMapping[a.actionId()] = &a;
    };

    // 更新actions
    module.updateActions(newActionsMapping, updatedBy);

    // 更新priorities：本模块优先级与跨模块连线合并后全量覆盖，
    // module_id均为当前模块（跨模块行的low端属于当前模块）
    vector<ActionPriority> mergedPriorities;
    mergedPriorities.reserve(priorityLinks.size() + dependencyLinks.size());
    for (const auto &[highId, lowId] : priorityLinks)
    {
        mergedPriorities.emplace_back(highId, lowId, *module.moduleId());
    }
    for (const auto &[highId, lowId] : dependencyLinks)
    {
        mergedPriorities.emplace_back(highId, lowId, *module.moduleId());
    }
    module.updatePriorities(std::move(mergedPriorities), updatedBy);

    co_return;
}
