#pragma once

#include <trantor/utils/Logger.h>
#include <string>
#include <cstdint>

/**
 * @brief 数据权限范围
 */
enum class Scope : std::int16_t
{
    All = 0,                       ///< 不限制
    CurrentDeptAndChildDepts = 1,  ///< 本部门及所有子部门
    CurrentDept = 2,               ///< 本部门
    CurrentUser = 3                ///< 本人
};

std::string toString(const Scope &scope);
