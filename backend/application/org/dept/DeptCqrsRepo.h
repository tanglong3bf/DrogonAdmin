#pragma once

#include "DeptResponse.h"
#include "domain/iam/role/DataScope.h"
#include "domain/org/dept/Dept.h"
#include "common/framework/DrAdminObject.hpp"
#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>
#include <memory>
#include <mutex>
#include <vector>

class DeptCqrsRepo : public DrAdminObject<DeptCqrsRepo>
{
  public:
    /**
     * @brief 按数据权限范围获取部门树
     *
     * 全量部门行缓存在进程内，各scope从缓存装配，不额外查库；
     * 本人scope无对应语义，直接返回空
     */
    drogon::Task<std::vector<DeptResponse>> getDeptTree(
        const DataScope &dataScope);

    /**
     * @brief 获取指定部门及其所有子部门的id
     */
    drogon::Task<std::vector<std::int32_t>> getDeptAndChildIds(
        std::int32_t deptId);

    /**
     * @brief 部门数据变更后失效缓存
     */
    void invalidateCache();

  private:
    /**
     * @brief 获取全量部门行，未命中缓存时查库重建
     */
    drogon::Task<std::shared_ptr<const std::vector<Dept>>> getCachedDepts();

    static drogon::orm::DbClientPtr dbClient();

    std::mutex cacheMtx_;
    std::shared_ptr<const std::vector<Dept>> cache_;
    // 代际号：写操作递增，重建结果仅当代际未变才写回，
    // 防止并发读把提交前取到的旧数据缓存回去
    std::uint64_t generation_{0};
};

using DeptCqrsRepoPtr = std::shared_ptr<DeptCqrsRepo>;
