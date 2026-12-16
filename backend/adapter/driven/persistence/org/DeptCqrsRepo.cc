#include "application/org/dept/DeptCqrsRepo.h"

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/CoroMapper.h>
#include <tuple>
#include <unordered_map>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_model::drogon_admin_db;

namespace
{
/// 子节点索引：父部门id -> 子部门行，兄弟间按 sort_num、dept_id 排序
using ChildrenIndex = unordered_map<int32_t, vector<const Dept *>>;

ChildrenIndex buildChildrenIndex(const vector<Dept> &depts)
{
    ChildrenIndex index;
    for (const auto &dept : depts)
    {
        if (dept.parentId())
        {
            index[*dept.parentId()].push_back(&dept);
        }
    }
    for (auto &entry : index)
    {
        ranges::sort(entry.second, {}, [](const Dept *dept) {
            return make_tuple(dept->sortNum(), *dept->deptId());
        });
    }
    return index;
}

const Dept *findDept(const vector<Dept> &depts, const int32_t deptId)
{
    const auto it = ranges::find_if(depts, [deptId](const Dept &dept) {
        return dept.deptId() == optional<int32_t>{deptId};
    });
    return it == depts.end() ? nullptr : &*it;
}

/// 递归装配node的子树
void assembleChildren(DeptResponse &node, const ChildrenIndex &childrenIndex)
{
    const auto it = childrenIndex.find(node.deptId());
    if (it == childrenIndex.end())
    {
        return;
    }
    for (const auto *child : it->second)
    {
        DeptResponse childNode{Dept{*child}};
        assembleChildren(childNode, childrenIndex);
        node.addChild(childNode);
    }
}

/// 递归收集子树的所有id
void collectDeptIds(const int32_t deptId,
                    const ChildrenIndex &childrenIndex,
                    vector<int32_t> &ids)
{
    ids.push_back(deptId);
    const auto it = childrenIndex.find(deptId);
    if (it == childrenIndex.end())
    {
        return;
    }
    for (const auto *child : it->second)
    {
        collectDeptIds(*child->deptId(), childrenIndex, ids);
    }
}
}  // namespace

Task<vector<DeptResponse>> DeptCqrsRepo::getDeptTree(const DataScope &dataScope)
{
    if (dataScope.scope == Scope::CurrentUser)
    {
        // 部门无“本人归属”概念，误配该scope直接无数据
        co_return {};
    }
    const auto depts = co_await getCachedDepts();

    if (dataScope.scope == Scope::CurrentDept)
    {
        // 仅本部门，单节点
        const auto *dept = findDept(*depts, dataScope.deptId);
        if (dept == nullptr)
        {
            co_return {};
        }
        vector<DeptResponse> tree;
        tree.emplace_back(Dept{*dept});
        co_return tree;
    }

    const auto childrenIndex = buildChildrenIndex(*depts);
    vector<DeptResponse> tree;
    if (dataScope.scope == Scope::CurrentDeptAndChildDepts)
    {
        // 以操作者本部门为根的子树
        const auto *dept = findDept(*depts, dataScope.deptId);
        if (dept == nullptr)
        {
            co_return {};
        }
        tree.emplace_back(Dept{*dept});
        assembleChildren(tree[0], childrenIndex);
        co_return tree;
    }
    if (dataScope.scope != Scope::All)
    {
        LOG_ERROR << "错误的 Scope :" << static_cast<int32_t>(dataScope.scope);
        // 非法scope按无数据兜底
        co_return {};
    }

    // All：全部根部门，根间同样排序
    vector<const Dept *> roots;
    for (const auto &dept : *depts)
    {
        if (!dept.parentId())
        {
            roots.push_back(&dept);
        }
    }
    ranges::sort(roots, {}, [](const Dept *dept) {
        return make_tuple(dept->sortNum(), *dept->deptId());
    });
    tree.reserve(roots.size());
    for (const auto *root : roots)
    {
        tree.emplace_back(Dept{*root});
        assembleChildren(tree.back(), childrenIndex);
    }
    co_return tree;
}

Task<vector<int32_t>> DeptCqrsRepo::getDeptAndChildIds(
    const std::int32_t deptId)
{
    // 基于进程内缓存计算子树，不受数据权限影响
    const auto depts = co_await getCachedDepts();
    vector<int32_t> ids;
    if (findDept(*depts, deptId) == nullptr)
    {
        // 部门不存在或已删除，仅保留本部门id
        ids.push_back(deptId);
        co_return ids;
    }
    const auto childrenIndex = buildChildrenIndex(*depts);
    collectDeptIds(deptId, childrenIndex, ids);
    co_return ids;
}

void DeptCqrsRepo::invalidateCache()
{
    std::lock_guard lock{cacheMtx_};
    ++generation_;
    cache_.reset();
}

Task<shared_ptr<const vector<Dept>>> DeptCqrsRepo::getCachedDepts()
{
    uint64_t generation = 0;
    {
        std::lock_guard lock{cacheMtx_};
        if (cache_)
        {
            co_return cache_;
        }
        generation = generation_;
    }

    CoroMapper<SysDept> mapper{dbClient()};
    const auto rows = co_await mapper.findBy(
        Criteria{SysDept::Cols::_deleted_by, CompareOperator::IsNull});
    auto depts = make_shared<vector<Dept>>();
    depts->reserve(rows.size());
    for (const auto &row : rows)
    {
        depts->emplace_back(Dept{row});
    }

    {
        std::lock_guard lock{cacheMtx_};
        // 期间无写操作才写回
        if (generation == generation_)
        {
            cache_ = shared_ptr<const vector<Dept>>{depts};
        }
    }
    co_return depts;
}

DbClientPtr DeptCqrsRepo::dbClient()
{
    static auto dbClient = app().getDbClient();
    return dbClient;
}
