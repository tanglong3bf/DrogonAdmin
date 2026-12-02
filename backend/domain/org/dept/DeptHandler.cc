#include "DeptHandler.h"

#include "common/exception/BusinessException.h"
#include <unordered_set>

using namespace std;
using namespace drogon;
using namespace drogon::orm;

Task<> DeptHandler::updateDept(Dept &dept,
                               const string &newName,
                               const int32_t version,
                               const int32_t updatedBy) const
{
    // 验证
    if (version != dept.version())
    {
        throw BusinessException{"更新期间数据发生变化，更新失败",
                                drogon::k409Conflict};
    }
    if (dept.name() == newName)
    {
        // 新旧名称相同，无需更新
        co_return;
    }
    co_await deptVerifier_->verifyDeptNameNotDuplicated(newName,
                                                        dept.parentId());

    // 更新值
    dept.updateName(newName, updatedBy);
}

Task<> DeptHandler::deleteDept(Dept &dept,
                               const int32_t version,
                               const int32_t deletedBy) const
{
    // 校验
    if (version != dept.version())
    {
        throw BusinessException{"删除期间数据发生变化，删除失败",
                                drogon::k409Conflict};
    }
    co_await deptVerifier_->verifyNoSubDept(*dept.deptId());
    co_await userVerifier_->verifyNoUserInDept(*dept.deptId());
    co_await roleVerifier_->verifyNoRolesBelongToDept(*dept.deptId());

    dept.remove(deletedBy);
}

// 又臭又长
Task<vector<Dept>> DeptHandler::sortDept(const optional<std::int32_t> &parentId,
                                         const vector<int32_t> &deptIds,
                                         const int32_t updatedBy) const
{
    const auto allDepts = co_await deptRepository_->getByParentId(parentId);
    if (parentId)
    {
        const auto parent = co_await deptRepository_->getById(*parentId);
        if (!parent)
        {
            throw BusinessException{"父部门不存在"};
        }
    }
    // 验证
    validateDeptIdsInAllDepts(deptIds, allDepts);
    if (allDepts.size() != deptIds.size())
    {
        throw BusinessException{"未指定全部部门"};
    }

    // 部门id到allDepts索引的映射
    unordered_map<int32_t, size_t> idToIndex;
    for (size_t i = 0; i < allDepts.size(); ++i)
    {
        auto id = *allDepts[i].deptId();
        idToIndex[id] = i;
    }

    // 哪些索引的部门已经被处理
    vector<bool> processed(allDepts.size(), false);

    // 排序结果
    vector<Dept> sortResult;
    sortResult.reserve(allDepts.size());

    size_t deptProcessedCount = 0;

    for (int32_t id : deptIds)
    {
        const auto it = idToIndex.find(id);
        if (it != idToIndex.end())
        {
            const int32_t newSortNum = deptProcessedCount++;
            const size_t idx = it->second;
            if (newSortNum != allDepts[idx].sortNum())
            {
                Dept dept = allDepts[idx];
                dept.updateSortNum(newSortNum, updatedBy);
                sortResult.push_back(std::move(dept));
            }
            processed[idx] = true;
        }
    }
    co_return sortResult;
}

void DeptHandler::validateDeptIdsInAllDepts(const vector<int32_t> &deptIds,
                                            const vector<Dept> &allDepts) const
{
    unordered_set<int32_t> allDeptIds;
    for (const auto &dept : allDepts)
    {
        allDeptIds.insert(*dept.deptId());
    }

    for (const auto &deptId : deptIds)
    {
        if (allDeptIds.count(deptId) == 0)
        {
            throw BusinessException{"部分部门不是指定部门的子部门"};
        }
    }
}
