#include "ModuleResponse.h"

#include <drogon/HttpResponse.h>
#include <algorithm>

using namespace std;

Json::Value toJsonArray(const vector<ActionResponse> &data);
Json::Value toJsonArray(const vector<ActionPriorityResponse> &data);

Json::Value toJsonArray(const vector<ModuleResponse> &data)
{
    Json::Value array(Json::arrayValue);
    for (const auto &item : data)
    {
        array.append(item.toJson());
    }
    return array;
}

namespace drogon
{
template <>
HttpResponsePtr toResponse(const vector<ModuleResponse> &response)
{
    Json::Value json;
    json["data"] = toJsonArray(response);
    return HttpResponse::newHttpJsonResponse(json);
}
};  // namespace drogon

ModuleResponse::ModuleResponse(const Module &module)
    : moduleId_(*module.moduleId()),
      name_(module.name()),
      description_(module.description()),
      sortNum_(module.sortNum()),
      parentId_(module.parentId()),
      version_(module.version())
{
}

Json::Value ModuleResponse::toJson() const
{
    Json::Value json;
    json["module_id"] = moduleId_;
    json["name"] = name_;
    if (description_)
    {
        json["description"] = *description_;
    }
    json["sort_num"] = sortNum_;
    if (parentId_)
    {
        json["parent_id"] = *parentId_;
    }
    json["version"] = version_;
    if (children_.size() > 0)
    {
        json["children"] = toJsonArray(children_);
    }
    if (actions_.size() > 0)
    {
        json["actions"] = toJsonArray(actions_);
    }
    if (actionPriorities_.size() > 0)
    {
        json["priorities"] = toJsonArray(actionPriorities_);
    }
    if (dependencyActionIds_.size() > 0)
    {
        Json::Value ids(Json::arrayValue);
        for (const auto id : dependencyActionIds_)
        {
            ids.append(id);
        }
        json["dependency_action_ids"] = ids;
    }
    if (dependencyPriorities_.size() > 0)
    {
        json["dependency_priorities"] = toJsonArray(dependencyPriorities_);
    }
    return json;
}

void ModuleResponse::appendAction(ActionResponse &action)
{
    actions_.emplace_back(action);
}

void ModuleResponse::appendPriority(ActionPriorityResponse &priority)
{
    actionPriorities_.emplace_back(priority);
}

void ModuleResponse::appendDependencyPriority(ActionPriorityResponse &priority)
{
    dependencyPriorities_.emplace_back(priority);
    const auto highId = priority.highId();
    if (std::find(dependencyActionIds_.begin(),
                  dependencyActionIds_.end(),
                  highId) == dependencyActionIds_.end())
    {
        dependencyActionIds_.push_back(highId);
    }
}

void ModuleResponse::addChild(ModuleResponse &child)
{
    assert(child.parentId_ == moduleId_);
    if (!isChildIdExist(child.moduleId_))
    {
        children_.emplace_back(child);
        child.parent_ = this;
    }
}

bool ModuleResponse::isChildIdExist(const std::int32_t id) noexcept
{
    for (const auto &child : children_)
    {
        if (child.moduleId_ == id)
        {
            return true;
        }
    }
    return false;
}
