#include "application/org/dept/DeptCqrsRepo.h"

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>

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
    switch (dataScope.scope)
    {
        case Scope::All:
        {
            const auto sql = sqlGenerator()->getSql("get_dept_tree");
            const auto dbResult = co_await dbClient()->execSqlCoro(sql);
            co_return buildTree(dbResult);
        }
        case Scope::CurrentDeptAndChildDepts:
        {
            // 以操作者本部门为递归根，只查该子树
            ParamList params{{"dept_id", dataScope.deptId}};
            const auto sql = sqlGenerator()->getSql("get_dept_subtree", params);
            const auto dbResult = co_await dbClient()->execSqlCoro(sql);
            co_return buildTree(dbResult);
        }
        case Scope::CurrentDept:
        {
            // 仅本部门，主键单行查询
            CoroMapper<SysDept> mapper{dbClient()};
            try
            {
                const auto sysDept = co_await mapper.findOne(
                    Criteria{SysDept::Cols::_dept_id, dataScope.deptId} &&
                    Criteria{SysDept::Cols::_deleted_by,
                             CompareOperator::IsNull});
                vector<DeptResponse> tree;
                tree.emplace_back(Dept{sysDept});
                co_return tree;
            }
            catch (const orm::UnexpectedRows &)
            {
                co_return {};
            }
        }
        case Scope::CurrentUser:
            // 部门无“本人归属”概念，误配该scope不发查询直接无数据
            co_return {};
    }
    LOG_ERROR << "错误的 Scope :" << static_cast<int32_t>(dataScope.scope);
    // 非法scope按无数据兜底
    co_return {};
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

vector<DeptResponse> DeptCqrsRepo::buildTree(const Result &dbResult) const
{
    vector<DeptResponse> result;
    result.reserve(10);
    for (const auto &row : dbResult)
    {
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
        // 无父节点：根部门，或父部门不在本次查询范围内（如子树锚点）
        result.emplace_back(item);
    }
    return result;
}
