#pragma once

#include "Scope.h"
#include <cstdint>
#include <vector>

/**
 * @brief 数据权限范围：操作者对某功能可见/可操作的数据边界
 */
struct DataScope
{
    Scope scope{Scope::All};
    std::int32_t userId{0};  ///< 操作者id，CurrentUser 时比对目标用户
    std::int32_t deptId{0};  ///< 操作者部门id，CurrentDept 时比对目标部门
    std::vector<std::int32_t> deptIds{};  ///< 允许的部门id集合

    /**
     * @brief 校验目标数据是否在允许范围内，越界抛出403异常
     *
     * @param targetDeptId 目标数据所属部门id
     * @param targetUserId 目标数据所属用户id
     */
    void validateAllows(std::int32_t targetDeptId,
                        std::int32_t targetUserId) const;
};
