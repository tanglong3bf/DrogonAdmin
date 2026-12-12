#include "ModuleVerifier.h"

#include "common/exception/BusinessException.h"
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
