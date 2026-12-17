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

ActionUpdateRequest::ActionUpdateRequest(const Json::Value &json)
{
    if (json.isMember("actions") &&
        json["actions"].type() == Json::arrayValue &&
        json["actions"].size() > 0)
    {
        for (const auto &itemInReq : json["actions"])
        {
            // 参数合法性检查
            for (const auto &itemProcessed : actions_)
            {
                if (itemProcessed.actionId() ==
                    itemInReq["action_id"].asInt64())
                {
                    throw BusinessException("actions中存在重复项");
                }
                else if (itemProcessed.code() == itemInReq["code"].asString())
                {
                    throw BusinessException("请求体中存在重复的code");
                }
                else if (itemProcessed.name() == itemInReq["name"].asString())
                {
                    throw BusinessException("请求体中存在重复的name");
                }
            }
            actions_.emplace_back(itemInReq);
        }
    }
    if (json.isMember("priorities") &&
        json["priorities"].type() == Json::arrayValue &&
        json["priorities"].size() > 0)
    {
        for (const auto &itemInReq : json["priorities"])
        {
            // 参数合法性检查
            for (const auto &itemProcessed : priorities_)
            {
                if (itemProcessed.highId() == itemInReq["high_id"].asInt64() &&
                    itemProcessed.lowId() == itemInReq["low_id"].asInt64())
                {
                    throw BusinessException("priorities中存在重复项");
                }
            }
            priorities_.emplace_back(itemInReq);
        }
    }
    // 参数合法性检查
    if (actions_.size() == 0 && priorities_.size() > 0)
    {
        throw BusinessException("actions为空时，priorities也应为空");
    }
    map<int64_t, int32_t> sortsMap;
    if (actions_.size() > 0)
    {
        sortsMap = actions_ | views::transform([](const ActionRequest &a) {
                       return make_pair(a.actionId(), a.sortNum());
                   }) |
                   ranges_utils::to<map<int64_t, int32_t>>();
    }
    if (priorities_.size() > 0)
    {
        for (const PriorityRequest &p : priorities_)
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

    // 跨模块前置功能ID
    if (json.isMember("dependency_action_ids"))
    {
        dependencyActionIds_ =
            getParam<std::vector<std::int32_t>, true>(json,
                                                      "dependency_action_ids",
                                                      {1, -1});
        unordered_set<std::int32_t> idsInReq;
        for (const auto id : dependencyActionIds_)
        {
            if (!idsInReq.insert(id).second)
            {
                throw BusinessException("dependency_action_ids中存在重复项");
            }
        }
    }
    // 跨模块依赖连线
    if (json.isMember("dependency_priorities"))
    {
        if (json["dependency_priorities"].type() != Json::arrayValue)
        {
            throw BusinessException("dependency_priorities必须是一个数组",
                                    drogon::k422UnprocessableEntity);
        }
        unordered_set<std::string> keysInReq;
        for (const auto &itemInReq : json["dependency_priorities"])
        {
            if (!itemInReq.isObject())
            {
                throw BusinessException("dependency_priorities的元素必须是对象",
                                        drogon::k422UnprocessableEntity);
            }
            PriorityRequest priorityInReq{itemInReq};
            const auto key = to_string(priorityInReq.highId()) + "_" +
                             to_string(priorityInReq.lowId());
            if (!keysInReq.insert(key).second)
            {
                throw BusinessException("dependency_priorities中存在重复项");
            }
            dependencyPriorities_.push_back(priorityInReq);
        }
    }
    // 参数合法性检查
    if (dependencyActionIds_.size() > 0 && dependencyPriorities_.size() == 0)
    {
        throw BusinessException(
            "dependency_action_ids非空时，dependency_priorities不能为空");
    }
    if (dependencyPriorities_.size() > 0)
    {
        unordered_set<int64_t> dependencyIdSet;
        unordered_set<int64_t> linkedHighs;
        for (const auto id : dependencyActionIds_)
        {
            dependencyIdSet.insert(id);
        }
        for (const PriorityRequest &p : dependencyPriorities_)
        {
            if (!dependencyIdSet.contains(p.highId()))
            {
                throw BusinessException(
                    "dependency_priorities中的high_id不属于跨模块前置功能");
            }
            if (!sortsMap.contains(p.lowId()))
            {
                throw BusinessException(
                    "dependency_priorities中的low_id不存在");
            }
            linkedHighs.insert(p.highId());
        }
        for (const auto id : dependencyActionIds_)
        {
            if (!linkedHighs.contains(id))
            {
                throw BusinessException(
                    "dependency_action_ids中的功能缺少对应的依赖连线");
            }
        }
    }

    version_ = getParam<int32_t, true>(json, "version", {0, -1});
}
