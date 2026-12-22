#include "ActionUpdateRequest.h"

#include "common/exception/BusinessException.h"
#include "common/util/ParamGetter.hpp"
#include "common/util/rangesUtils.hpp"
#include <drogon/HttpRequest.h>
#include <string>
#include <unordered_set>
#include <utility>
#include <ranges>

using namespace std;
using namespace drogon_admin;
using namespace drogon_admin::util;

namespace drogon
{
template <>
ActionUpdateRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    ActionUpdateRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

namespace
{
// 优先级连线复合键：(high_id, low_id)
const auto priorityKey = [](const PriorityRequest &p) {
    return make_pair(p.highId(), p.lowId());
};

void parseActions(const Json::Value &json, vector<ActionRequest> &actions)
{
    if (!(json.isMember("actions") &&
          json["actions"].type() == Json::arrayValue &&
          json["actions"].size() > 0))
    {
        return;
    }
    for (const auto &itemInReq : json["actions"])
    {
        actions.emplace_back(itemInReq);
    }
    if (ranges_utils::hasDuplicate(actions, &ActionRequest::actionId))
    {
        throw BusinessException("actions中存在重复项");
    }
    if (ranges_utils::hasDuplicate(actions, &ActionRequest::code))
    {
        throw BusinessException("请求体中存在重复的code");
    }
    if (ranges_utils::hasDuplicate(actions, &ActionRequest::name))
    {
        throw BusinessException("请求体中存在重复的name");
    }
}

void parsePriorities(const Json::Value &json,
                     vector<PriorityRequest> &priorities)
{
    if (!(json.isMember("priorities") &&
          json["priorities"].type() == Json::arrayValue &&
          json["priorities"].size() > 0))
    {
        return;
    }
    for (const auto &itemInReq : json["priorities"])
    {
        priorities.emplace_back(itemInReq);
    }
    if (ranges_utils::hasDuplicate(priorities, priorityKey))
    {
        throw BusinessException("priorities中存在重复项");
    }
}

map<int64_t, int32_t> buildSortsMap(const vector<ActionRequest> &actions)
{
    return actions | views::transform([](const ActionRequest &a) {
               return make_pair(a.actionId(), a.sortNum());
           }) |
           ranges_utils::to<map<int64_t, int32_t>>();
}

void validatePriorities(const vector<ActionRequest> &actions,
                        const vector<PriorityRequest> &priorities,
                        const map<int64_t, int32_t> &sortsMap)
{
    if (actions.size() == 0 && priorities.size() > 0)
    {
        throw BusinessException("actions为空时，priorities也应为空");
    }
    for (const PriorityRequest &p : priorities)
    {
        const auto highIter = sortsMap.find(p.highId());
        const auto lowIter = sortsMap.find(p.lowId());
        if (highIter == sortsMap.end() || lowIter == sortsMap.end())
        {
            throw BusinessException("priorities中的action_id不存在");
        }
        if (highIter->second > lowIter->second)
        {
            throw BusinessException("权限优先级应该满足排序的条件");
        }
    }
}

void parseDependencyActionIds(const Json::Value &json,
                              vector<int32_t> &dependencyActionIds)
{
    if (!json.isMember("dependency_action_ids"))
    {
        return;
    }
    dependencyActionIds =
        getParam<vector<int32_t>, true>(json, "dependency_action_ids", {1, -1});
    if (ranges_utils::hasDuplicate(dependencyActionIds, std::identity{}))
    {
        throw BusinessException("dependency_action_ids中存在重复项");
    }
}

void parseDependencyPriorities(const Json::Value &json,
                               vector<PriorityRequest> &dependencyPriorities)
{
    if (!json.isMember("dependency_priorities"))
    {
        return;
    }
    if (json["dependency_priorities"].type() != Json::arrayValue)
    {
        throw BusinessException("dependency_priorities必须是一个数组",
                                drogon::k422UnprocessableEntity);
    }
    for (const auto &itemInReq : json["dependency_priorities"])
    {
        if (!itemInReq.isObject())
        {
            throw BusinessException("dependency_priorities的元素必须是对象",
                                    drogon::k422UnprocessableEntity);
        }
        dependencyPriorities.emplace_back(itemInReq);
    }
    if (ranges_utils::hasDuplicate(dependencyPriorities, priorityKey))
    {
        throw BusinessException("dependency_priorities中存在重复项");
    }
}

void validateDependencyLinks(
    const vector<int32_t> &dependencyActionIds,
    const vector<PriorityRequest> &dependencyPriorities,
    const map<int64_t, int32_t> &sortsMap)
{
    if (dependencyActionIds.size() > 0 && dependencyPriorities.size() == 0)
    {
        throw BusinessException(
            "dependency_action_ids非空时，dependency_priorities不能为空");
    }
    const unordered_set<int64_t> dependencyIdSet(dependencyActionIds.begin(),
                                                 dependencyActionIds.end());
    unordered_set<int64_t> linkedHighs;
    for (const PriorityRequest &p : dependencyPriorities)
    {
        if (!dependencyIdSet.contains(p.highId()))
        {
            throw BusinessException(
                "dependency_priorities中的high_id不属于跨模块前置功能");
        }
        if (!sortsMap.contains(p.lowId()))
        {
            throw BusinessException("dependency_priorities中的low_id不存在");
        }
        linkedHighs.insert(p.highId());
    }
    for (const auto id : dependencyActionIds)
    {
        if (!linkedHighs.contains(id))
        {
            throw BusinessException(
                "dependency_action_ids中的功能缺少对应的依赖连线");
        }
    }
}
}  // namespace

ActionUpdateRequest::ActionUpdateRequest(const Json::Value &json)
{
    parseActions(json, actions_);
    parsePriorities(json, priorities_);
    const map<int64_t, int32_t> sortsMap = buildSortsMap(actions_);
    validatePriorities(actions_, priorities_, sortsMap);
    parseDependencyActionIds(json, dependencyActionIds_);
    parseDependencyPriorities(json, dependencyPriorities_);
    validateDependencyLinks(dependencyActionIds_,
                            dependencyPriorities_,
                            sortsMap);
    version_ = getParam<int32_t, true>(json, "version", {0, -1});
}
