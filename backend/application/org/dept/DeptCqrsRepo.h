#pragma once

#include "DeptResponse.h"
#include "domain/iam/role/DataScope.h"
#include "common/framework/DrAdminObject.hpp"
#include "SqlGenerator/src/SqlGenerator.h"
#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>
#include <memory>

class DeptCqrsRepo : public DrAdminObject<DeptCqrsRepo>
{
  public:
    /**
     * @brief 获取部门树
     *
     * get_dept_tree应该保证查询结果的顺序，buildTree中不做检查
     *
     * @param dataScope 数据权限范围，范围外的部门节点被过滤
     */
    drogon::Task<std::vector<DeptResponse>> getDeptTree(
        const DataScope &dataScope) const;

    /**
     * @brief 获取指定部门及其所有子部门的id
     */
    drogon::Task<std::vector<std::int32_t>> getDeptAndChildIds(
        std::int32_t deptId) const;

  protected:
    /**
     * @brief 在树中找到指定id的部门
     */
    DeptResponse *findById(const std::vector<DeptResponse> &tree,
                           const std::int32_t deptId) const;

    /**
     * @brief 根据数据库查询结果构造一棵树
     *
     * 范围外的行被跳过；父节点不在结果中的行作为根节点
     */
    std::vector<DeptResponse> buildTree(const drogon::orm::Result &dbResult,
                                        const DataScope &dataScope) const;

  private:
    static tl::sql::SqlGenerator *sqlGenerator();
    static drogon::orm::DbClientPtr dbClient();
};

using DeptCqrsRepoPtr = std::shared_ptr<DeptCqrsRepo>;
