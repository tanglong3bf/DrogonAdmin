#pragma once

#include "Dept.h"
#include "common/framework/DbCommon.h"
#include "common/framework/DrAdminObject.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/utils/coroutine.h>
#include <memory>

/**
 * @brief 部门仓库
 */
class DeptRepository : public DrAdminObject<DeptRepository>
{
    using DbClientPtr = drogon::orm::DbClientPtr;

  public:
    /**
     * @brief 指定父部门id，获取最大的sort_num，传空表示根
     */
    drogon::Task<std::optional<std::int32_t>> getMaxSubDeptSortNum(
        const std::optional<std::int32_t> parentId,
        const DbClientPtr & = drogon::app().getDbClient()) const;

    /**
     * @brief 存储部门数据
     */
    drogon::Task<> save(
        const Dept &dept,
        const DbClientPtr & = drogon::app().getDbClient()) const;

    /**
     * @brief 根据部门id获取数据
     */
    drogon::Task<std::optional<Dept>> getById(const std::int32_t deptId) const;

    /**
     * @brief 统计指定父部门id下指定名称的数量
     */
    drogon::Task<std::int32_t> countNameByParentId(
        const std::string &name,
        const std::optional<std::int32_t> &parentId) const;

    /**
     * @brief 统计指定部门有多少个子部门
     */
    drogon::Task<std::size_t> countSubDept(const std::int32_t deptId) const;

    /**
     * @brief 批量获取部门
     */
    drogon::Task<std::vector<Dept>> getByIds(
        const std::vector<std::int32_t> &idsVector) const;

    /**
     * @brief 获取指定部门下的所有子部门
     */
    drogon::Task<std::vector<Dept>> getByParentId(
        const std::optional<std::int32_t> &parentId) const;

    /**
     * @brief 批量存储部门（新增、更新、删除）
     */
    drogon::Task<> multiSave(const std::vector<Dept> &depts,
                             const std::vector<std::int32_t> &versions,
                             const DbClientPtr &dbClient = ::dbClient()) const;
};

using DeptRepositoryPtr = std::shared_ptr<DeptRepository>;
