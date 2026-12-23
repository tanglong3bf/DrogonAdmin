#pragma once

#include "DeptAssembler.h"
#include "DeptCreateRequest.h"
#include "DeptCqrsRepo.h"
#include "DeptResponse.h"
#include "DeptSortRequest.h"
#include "DeptUpdateRequest.h"
#include "application/iam/role/RoleService.h"
#include "domain/iam/role/DataScope.h"
#include "domain/org/dept/DeptHandler.h"
#include "common/framework/UnitOfWork.h"
#include <drogon/utils/coroutine.h>

class DeptService : public DrAdminObject<DeptService>
{
  public:
    DeptService() = default;

    /**
     * @brief 获取部门树
     */
    drogon::Task<std::vector<DeptResponse>> getDeptTree(
        const DataScope &dataScope) const;

    /**
     * @brief 创建部门
     */
    drogon::Task<> createDept(const DeptCreateRequest &request,
                              std::int32_t createdBy) const;

    /**
     * @brief 更新部门名称
     */
    drogon::Task<> updateDept(std::int32_t deptId,
                              const DeptUpdateRequest &request,
                              std::int32_t updatedBy,
                              const DataScope &dataScope) const;

    /**
     * @brief 删除指定部门
     */
    drogon::Task<> deleteDept(std::int32_t deptId,
                              std::int32_t version,
                              std::int32_t deletedBy,
                              const DataScope &dataScope) const;

    /**
     * @brief 排序指定部门
     */
    drogon::Task<> sortDept(const DeptSortRequest &request,
                            const std::int32_t updatedBy,
                            const DataScope &dataScope) const;

    /**
     * @brief 使部门树进程内缓存失效
     */
    void invalidateCache() const;

  private:
    DeptCqrsRepoPtr deptCqrsRepo_{
        drogon::DrClassMap::getSingleInstance<DeptCqrsRepo>()};
    DeptRepositoryPtr deptRepository_{
        drogon::DrClassMap::getSingleInstance<DeptRepository>()};
    DeptAssemblerPtr deptAssembler_{
        drogon::DrClassMap::getSingleInstance<DeptAssembler>()};
    DeptHandlerPtr deptHandler_{
        drogon::DrClassMap::getSingleInstance<DeptHandler>()};
    RoleServicePtr roleService_{
        drogon::DrClassMap::getSingleInstance<RoleService>()};
    UnitOfWorkPtr unitOfWork_{
        drogon::DrClassMap::getSingleInstance<UnitOfWork>()};
};

using DeptServicePtr = std::shared_ptr<DeptService>;
