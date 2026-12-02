#include "DeptVerifier.h"
#include <drogon/HttpTypes.h>

#include "common/exception/BusinessException.h"

using namespace std;
using namespace drogon;
using namespace drogon::orm;

Task<> DeptVerifier::verifyDepartmentExists(const int32_t deptId) const
{
    const auto dept = co_await deptRepository_->getById(deptId);
    if (!dept)
    {
        LOG_WARN << "部门校验失败：指定的部门id不存在，deptId=" << deptId;
        throw BusinessException("指定的部门id不存在");
    }
}

Task<> DeptVerifier::verifyDeptNameNotDuplicated(
    const string &name,
    const optional<int32_t> &parentId) const
{
    const auto count =
        co_await deptRepository_->countNameByParentId(name, parentId);
    if (count > 0)
    {
        LOG_WARN << "部门校验失败：部门名称冲突，name=" << name << ", parentId="
                 << (parentId ? to_string(parentId.value()) : "(null)");
        throw BusinessException("部门名称冲突", drogon::k409Conflict);
    }
}

Task<> DeptVerifier::verifyNoSubDept(const int32_t deptId) const
{
    const auto count = co_await deptRepository_->countSubDept(deptId);
    if (count > 0)
    {
        LOG_WARN << "部门校验失败：指定部门包含子部门，deptId=" << deptId;
        throw BusinessException("指定部门包含子部门", drogon::k409Conflict);
    }
}

Task<> DeptVerifier::verifyDeptIdsExist(
    const vector<std::int32_t> deptIds) const
{
    const auto dept = co_await deptRepository_->getByIds(deptIds);
    if (dept.size() != deptIds.size())
    {
        LOG_WARN << "部门校验失败：部分部门不存在，请求数量=" << deptIds.size()
                 << ", 实际查到=" << dept.size();
        throw BusinessException("部分部门id不存在");
    }
}
