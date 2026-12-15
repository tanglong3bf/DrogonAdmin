#pragma once

#include "domain/iam/role/DataScope.h"
#include <drogon/orm/Criteria.h>
#include <trantor/utils/Logger.h>
#include <string>
#include <cstdint>

/**
 * @brief 将数据权限范围翻译为查询过滤条件（持久化层专用）
 *
 * @param dataScope 数据权限范围
 * @param deptCol 部门列名，如 SysUser::Cols::_dept_id
 * @param userCol 用户列名，如 SysUser::Cols::_user_id
 */
inline drogon::orm::Criteria buildScopeCriteria(const DataScope &dataScope,
                                                const std::string &deptCol,
                                                const std::string &userCol)
{
    using namespace drogon::orm;
    switch (dataScope.scope)
    {
        case Scope::All:
            return {};
        case Scope::CurrentDeptAndChildDepts:
            return {deptCol, CompareOperator::In, dataScope.deptIds};
        case Scope::CurrentDept:
            return {deptCol, dataScope.deptId};
        case Scope::CurrentUser:
            return {userCol, dataScope.userId};
    }
    LOG_ERROR << "错误的 Scope :" << static_cast<int32_t>(dataScope.scope);
    // 非法scope按最窄处理：匹配不到任何数据
    return {userCol, -1};
}
