#include "application/org/dept/DeptCqrsRepo.h"

#include <drogon/HttpAppFramework.h>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace tl::sql;
using namespace drogon_model::drogon_admin_db;

namespace
{
/// 递归收集部门子树的所有id
void collectDeptIds(const DeptResponse &dept, vector<int32_t> &ids)
{
    ids.push_back(dept.deptId());
    for (const auto &child : dept.children())
    {
        collectDeptIds(child, ids);
    }
}

/// 部门行是否在数据权限范围内
bool inScope(const DataScope &dataScope, const int32_t deptId)
{
    switch (dataScope.scope)
    {
        case Scope::All:
            return true;
        case Scope::CurrentDeptAndChildDepts:
            return std::ranges::find(dataScope.deptIds, deptId) !=
                   dataScope.deptIds.end();
        case Scope::CurrentDept:
            return deptId == dataScope.deptId;
        case Scope::CurrentUser:
            // 部门无“本人归属”概念，误配该scope按无数据兜底
            return false;
    }
    LOG_ERROR << "错误的 Scope :" << static_cast<int32_t>(dataScope.scope);
    return false;
}
}  // namespace

SqlGenerator *DeptCqrsRepo::sqlGenerator()
{
    static auto *plugin = app().getPlugin<tl::sql::SqlGenerator>();
    return plugin;
}

DbClientPtr DeptCqrsRepo::dbClient()
{
    static auto dbClient = app().getDbClient();
    return dbClient;
}

Task<vector<DeptResponse>> DeptCqrsRepo::getDeptTree(
    const DataScope &dataScope) const
{
    const auto sql = sqlGenerator()->getSql("get_dept_tree");
    const auto dbResult = co_await dbClient()->execSqlCoro(sql);

    co_return buildTree(dbResult, dataScope);
}

Task<vector<int32_t>> DeptCqrsRepo::getDeptAndChildIds(
    const std::int32_t deptId) const
{
    // 内部计算子树，不受数据权限影响
    const auto tree = co_await getDeptTree(DataScope{});
    const auto *dept = findById(tree, deptId);
    vector<int32_t> ids;
    if (dept == nullptr)
    {
        // 部门不在树中（如已删除），仅保留本部门id
        ids.push_back(deptId);
        co_return ids;
    }
    collectDeptIds(*dept, ids);
    co_return ids;
}

DeptResponse *DeptCqrsRepo::findById(const vector<DeptResponse> &tree,
                                     const std::int32_t deptId) const
{
    for (auto &item : tree)
    {
        if (item.deptId() == deptId)
        {
            return const_cast<DeptResponse *>(&item);
        }
        else if (item.children().size() > 0)
        {
            auto result = findById(item.children(), deptId);
            if (result != nullptr)
            {
                return result;
            }
        }
    }
    // 如果get_dept_tree没有问题，理论上不会走到这里
    return nullptr;
};

vector<DeptResponse> DeptCqrsRepo::buildTree(const Result &dbResult,
                                             const DataScope &dataScope) const
{
    vector<DeptResponse> result;
    result.reserve(10);
    for (const auto &row : dbResult)
    {
        const auto deptId = row["dept_id"].as<int32_t>();
        if (!inScope(dataScope, deptId))
        {
            continue;
        }
        DeptResponse item{Dept{SysDept{row}}};
        if (item.parentId())
        {
            auto *parent = findById(result, *item.parentId());
            if (parent != nullptr)
            {
                parent->addChild(item);
                continue;
            }
        }
        // 无父节点：根部门，或父部门被数据权限过滤掉而成为子树根
        result.emplace_back(item);
    }
    return result;
}
