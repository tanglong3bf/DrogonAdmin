#include "ModuleUpdater.h"

#include "domain/iam/module/Action.h"
#include "domain/iam/module/ActionPriority.h"
#include "common/util/rangesUtils.hpp"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <ranges>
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
    auto codes =
        request.actions() |
        views::transform([](const ActionRequest &a) { return a.code(); }) |
        ranges_utils::to<vector>();
    // 已有id
    auto ids = request.actions() | views::filter([](const ActionRequest &a) {
                   return a.actionId() < INT32_MAX;
               }) |
               views::transform([](const ActionRequest &a) {
                   return static_cast<int32_t>(a.actionId());
               }) |
               ranges_utils::to<vector>();
    co_await moduleVerifier_->verifyActionCodesNotDuplicated(ids, codes);

    const vector<int32_t> actionIds =
        request.actions() | views::filter([](const ActionRequest &a) {
            return a.actionId() < INT32_MAX;
        }) |
        views::transform([](const ActionRequest &a) {
            return static_cast<int32_t>(a.actionId());
        }) |
        ranges_utils::to<vector>();

    if (actionIds.size() > 0)
    {
        co_await moduleVerifier_->verifyActionsBelongsToModule(
            *module.moduleId(), actionIds);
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

    // 跨模块前置依赖校验
    vector<pair<int64_t, int64_t>> dependencyLinks;
    dependencyLinks.reserve(request.dependencyPriorities().size());
    for (const auto &p : request.dependencyPriorities())
    {
        dependencyLinks.emplace_back(p.highId(), p.lowId());
    }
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
        vector<pair<int64_t, int64_t>> allLinks;
        allLinks.reserve(request.priorities().size() + dependencyLinks.size());
        for (const auto &p : request.priorities())
        {
            allLinks.emplace_back(p.highId(), p.lowId());
        }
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
    mergedPriorities.reserve(request.priorities().size() +
                             dependencyLinks.size());
    for (const auto &p : request.priorities())
    {
        mergedPriorities.emplace_back(p.highId(),
                                      p.lowId(),
                                      *module.moduleId());
    }
    for (const auto &p : request.dependencyPriorities())
    {
        mergedPriorities.emplace_back(p.highId(),
                                      p.lowId(),
                                      *module.moduleId());
    }
    module.updatePriorities(std::move(mergedPriorities), updatedBy);

    co_return;
}
