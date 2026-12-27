#include "application/iam/menu/MenuCqrsRepo.h"

#include "SqlGenerator/src/PreparedExec.h"
#include "common/framework/DbCommon.h"
#include <drogon/HttpAppFramework.h>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_model::drogon_admin_db;
using namespace tl::sql;

Task<vector<MenuResponse>> MenuCqrsRepo::getMenuTree() const
{
    const auto sql = sqlGenerator()->getSql("get_menu_tree");
    const auto dbResult = co_await execPreparedCoro(::dbClient(), sql);

    co_return buildTree(dbResult);
}

Task<vector<MenuResponse>> MenuCqrsRepo::getMenuTreeByActions(
    const vector<string> &actionCodes) const
{
    Json::Value actionCodesJson(Json::arrayValue);
    for (const auto &code : actionCodes)
    {
        actionCodesJson.append(code);
    }
    const auto sql = sqlGenerator()->getSql(
        "get_menu_tree_by_actions",
        {{"action_codes", actionCodesJson},
         {"has_actions", static_cast<int32_t>(actionCodes.empty() ? 0 : 1)}});
    const auto dbResult = co_await execPreparedCoro(::dbClient(), sql);

    co_return buildTree(dbResult);
}

MenuResponse *MenuCqrsRepo::findById(const vector<MenuResponse> &tree,
                                     const int32_t menuId) const
{
    for (auto &item : tree)
    {
        if (item.menuId() == menuId)
        {
            return const_cast<MenuResponse *>(&item);
        }
        else if (item.children().size() > 0)
        {
            auto result = findById(item.children(), menuId);
            if (result != nullptr)
            {
                return result;
            }
        }
    }
    // getMenuTree应该保证parent先于child被查出，理论上不会走到这里
    return nullptr;
}

vector<MenuResponse> MenuCqrsRepo::buildTree(const Result &dbResult) const
{
    vector<MenuResponse> result;
    result.reserve(16);
    for (const auto &row : dbResult)
    {
        MenuResponse item{Menu{SysMenu{row}}};
        if (item.parentId())
        {
            auto *parent = findById(result, *item.parentId());
            parent->addChild(item);
        }
        else
        {
            result.emplace_back(item);
        }
    }
    return result;
}
