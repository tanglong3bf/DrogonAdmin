#include "ModuleVerifier.h"

#include "common/exception/BusinessException.h"
#include <unordered_map>
#include <unordered_set>

using namespace std;
using namespace drogon;

Task<> ModuleVerifier::verifyNoSubmodule(const int32_t moduleId) const
{
    const auto count = co_await moduleRepository_->countSubModule(moduleId);
    if (count > 0)
    {
        LOG_WARN << "模块校验失败：指定模块包含子模块，moduleId=" << moduleId;
        throw BusinessException("指定模块包含子模块", drogon::k409Conflict);
    }
}

Task<> ModuleVerifier::verifyModuleExists(const int32_t moduleId) const
{
    const auto module = co_await moduleRepository_->getById(moduleId);
    if (!module)
    {
        LOG_WARN << "模块校验失败：指定的模块id不存在，moduleId=" << moduleId;
        throw BusinessException("指定的模块id不存在");
    }
}

Task<> ModuleVerifier::verifyModuleNameNotDuplicated(
    const string &name,
    const optional<int32_t> parentId) const
{
    const auto count =
        co_await moduleRepository_->countNameByParentId(name, parentId);
    if (count > 0)
    {
        LOG_WARN << "模块校验失败：模块名称冲突，name=" << name << ", parentId="
                 << (parentId ? to_string(parentId.value()) : "(null)");
        throw BusinessException("模块名称冲突", drogon::k409Conflict);
    }
}

Task<> ModuleVerifier::verifyActionExists(const int32_t actionId) const
{
    const auto action = co_await moduleRepository_->getActionById(actionId);
    if (!action)
    {
        LOG_WARN << "模块校验失败：指定的功能id不存在，actionId=" << actionId;
        throw BusinessException("指定的功能id不存在");
    }
}

Task<> ModuleVerifier::verifyActionsBelongsToModule(
    const std::int32_t moduleId,
    const vector<std::int32_t> &actionIds) const
{
    assert(actionIds.size() > 0);

    const auto actions = co_await moduleRepository_->getActionByIds(actionIds);

    if (actions.size() != actionIds.size())
    {
        LOG_WARN << "模块校验失败：部分功能不存在，moduleId=" << moduleId
                 << ", actionIds 数量=" << actionIds.size()
                 << ", 实际查到=" << actions.size();
        throw BusinessException("指定的功能id不存在");
    }
    for (const auto &action : actions)
    {
        if (action.moduleId() != moduleId)
        {
            LOG_WARN << "模块校验失败：功能不属于指定模块，moduleId="
                     << moduleId << ", actionId=" << action.actionId()
                     << ", 实际 moduleId=" << action.moduleId();
            throw BusinessException("指定的功能id不属于指定的模块");
        }
    }
}

drogon::Task<> ModuleVerifier::verifyActionCodesNotDuplicated(
    const std::vector<int32_t> &actionIds,
    const std::vector<std::string> &codes) const
{
    const auto count = co_await moduleRepository_->countCodes(actionIds, codes);
    if (count > 0)
    {
        LOG_WARN << "模块校验失败：功能代码冲突，传入 codes 数量="
                 << codes.size() << ", 数据库冲突数量=" << count;
        throw BusinessException("功能代码冲突", drogon::k409Conflict);
    }
}

drogon::Task<> ModuleVerifier::verifyActionsMatchModule(
    const std::int32_t moduleId,
    const std::vector<std::int32_t> &actionIds) const
{
    const auto actions =
        co_await moduleRepository_->getActionsByModuleId(moduleId);

    unordered_set<int32_t> moduleActionIds;
    for (const auto &action : actions)
    {
        moduleActionIds.insert(static_cast<int32_t>(action.actionId()));
    }
    const unordered_set<int32_t> requestedActionIds(actionIds.begin(),
                                                    actionIds.end());
    if (requestedActionIds != moduleActionIds)
    {
        LOG_WARN << "模块校验失败：功能列表与模块全部功能不一致，moduleId="
                 << moduleId << ", 传入数量=" << actionIds.size()
                 << ", 模块功能数量=" << moduleActionIds.size();
        throw BusinessException("permissions必须与模块下的全部功能一致",
                                drogon::k422UnprocessableEntity);
    }
}

Task<> ModuleVerifier::verifyDependencyActions(
    const std::int32_t moduleId,
    const vector<std::int32_t> &dependencyActionIds,
    const vector<pair<int64_t, int64_t>> &dependencyLinks,
    const unordered_map<int64_t, bool> &lowDataPermissions) const
{
    assert(dependencyActionIds.size() > 0);

    const auto actions =
        co_await moduleRepository_->getActionByIds(dependencyActionIds);
    if (actions.size() != dependencyActionIds.size())
    {
        LOG_WARN << "模块校验失败：部分跨模块前置功能不存在，moduleId="
                 << moduleId << ", 传入数量=" << dependencyActionIds.size()
                 << ", 实际查到=" << actions.size();
        throw BusinessException("指定的跨模块前置功能不存在");
    }
    unordered_map<int64_t, bool> highDataPermissions;
    for (const auto &action : actions)
    {
        if (action.moduleId() == moduleId)
        {
            LOG_WARN << "模块校验失败：跨模块前置功能属于当前模块，moduleId="
                     << moduleId << ", actionId=" << action.actionId();
            throw BusinessException("跨模块前置功能不能属于当前模块");
        }
        highDataPermissions[action.actionId()] = action.hasDataPermission();
    }
    for (const auto &[highId, lowId] : dependencyLinks)
    {
        const auto lowIter = lowDataPermissions.find(lowId);
        const bool lowHasDataPermission =
            lowIter != lowDataPermissions.end() && lowIter->second;
        if (highDataPermissions[highId] && !lowHasDataPermission)
        {
            LOG_WARN << "模块校验失败：跨模块依赖违反数据权限规则，moduleId="
                     << moduleId << ", 前置功能ID=" << highId
                     << ", 依赖功能ID=" << lowId;
            throw BusinessException("非数据权限节点不可依赖于数据权限节点");
        }
    }
}

Task<> ModuleVerifier::verifyActionsNotReferencedAsDependency(
    const std::int32_t moduleId,
    const vector<std::int32_t> &actionIds) const
{
    assert(actionIds.size() > 0);

    const auto count =
        co_await moduleRepository_->countDependencyReferences(moduleId,
                                                              actionIds);
    if (count > 0)
    {
        LOG_WARN << "模块校验失败：功能被其他模块引用为前置功能，moduleId="
                 << moduleId << ", actionIds 数量=" << actionIds.size()
                 << ", 引用边数量=" << count;
        throw BusinessException("功能已被其他模块引用为前置功能",
                                drogon::k409Conflict);
    }
}

Task<> ModuleVerifier::verifyDependencyNoCycle(
    const std::int32_t moduleId,
    const vector<pair<int64_t, int64_t>> &allLinks,
    const vector<pair<int64_t, int64_t>> &crossLinks) const
{
    assert(crossLinks.size() > 0);

    // 全量依赖边 = 其他模块的历史边 + 当前模块本次提交的边（全量替换语义）
    const auto prioritiesInDb = co_await moduleRepository_->getAllPriorities();
    unordered_map<int64_t, vector<int64_t>> adjacency;
    for (const auto &priority : prioritiesInDb)
    {
        if (priority.moduleId() != moduleId)
        {
            adjacency[priority.highId()].push_back(priority.lowId());
        }
    }
    for (const auto &[highId, lowId] : allLinks)
    {
        adjacency[highId].push_back(lowId);
    }

    // 环只可能由本次新增的跨模块边引入：从low出发沿依赖方向可达high即成环
    for (const auto &[highId, lowId] : crossLinks)
    {
        vector<int64_t> stack{lowId};
        unordered_set<int64_t> visited;
        while (!stack.empty())
        {
            const auto current = stack.back();
            stack.pop_back();
            if (current == highId)
            {
                LOG_WARN << "模块校验失败：跨模块前置依赖存在循环，moduleId="
                         << moduleId
                         << ", 跨模块连线数量=" << crossLinks.size();
                throw BusinessException(
                    "跨模块前置依赖存在循环，请检查依赖连线");
            }
            if (!visited.insert(current).second)
            {
                continue;
            }
            const auto iter = adjacency.find(current);
            if (iter != adjacency.end())
            {
                for (const auto next : iter->second)
                {
                    stack.push_back(next);
                }
            }
        }
    }
}
