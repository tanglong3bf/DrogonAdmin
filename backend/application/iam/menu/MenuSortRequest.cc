#include "MenuSortRequest.h"

#include "common/util/ParamGetter.hpp"
#include "common/util/rangesUtils.hpp"
#include "common/exception/BusinessException.h"
#include <drogon/HttpRequest.h>
#include <ranges>

using namespace std;
using namespace drogon_admin;
using namespace drogon_admin::util;

namespace drogon
{
template <>
MenuSortRequest fromRequest(const HttpRequest &req)
{
    auto jsonPtr = req.getJsonObject();
    if (jsonPtr == nullptr)
    {
        throw BusinessException("请求体格式错误，请使用application/json");
    }
    MenuSortRequest request(*jsonPtr);
    return request;
}
};  // namespace drogon

MenuSortRequest::MenuSortRequest(const Json::Value &json)
{
    // parent_id 可以不传（排根菜单），但传了就必须是合法整数
    if (json.isMember("parent_id") && !json["parent_id"].isInt64())
    {
        throw BusinessException{"parent_id必须是一个整数",
                                drogon::k422UnprocessableEntity};
    }
    parentId_ = getParam<int32_t>(json, "parent_id", {1, -1});
    if (json.isMember("menus") && json["menus"].isArray())
    {
        for (const auto &jsonItem : json["menus"])
        {
            MenuSortItem item;
            item.menuId = getParam<int32_t, true>(jsonItem, "menu_id");
            item.version = getParam<int32_t, true>(jsonItem, "version");
            menus_.emplace_back(item);
        }
    }
    if (menus_.size() == 0)
    {
        throw BusinessException("缺少必备参数：menus",
                                drogon::k422UnprocessableEntity);
    }
    if (drogon_admin::ranges_utils::hasDuplicate(menus_, &MenuSortItem::menuId))
    {
        throw BusinessException("menus中存在重复项",
                                drogon::k422UnprocessableEntity);
    }
}

vector<int32_t> MenuSortRequest::menuIds() const
{
    return menus_ |
           views::transform([](const auto &item) { return item.menuId; }) |
           ranges_utils::to<vector>();
}
