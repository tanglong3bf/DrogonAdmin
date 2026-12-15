#pragma once

#include "application/org/dept/DeptCqrsRepo.h"
#include "domain/iam/role/DataScope.h"
#include "common/framework/DrAdminObject.hpp"
#include <drogon/Attribute.h>
#include <drogon/utils/coroutine.h>
#include <cstdint>
#include <memory>
#include <string_view>

/**
 * @brief 数据权限解析器：解析操作者对指定功能的数据边界
 */
class DataScopeResolver : public DrAdminObject<DataScopeResolver>
{
  public:
    /**
     * @brief 解析操作者对指定功能代码的数据权限范围
     *
     * @param attr 请求属性，由 LoginCheckFilter 写入
     * @param code 功能代码，如 user:query
     */
    drogon::Task<DataScope> resolve(const drogon::AttributesPtr &attr,
                                    std::string_view code) const;

    /**
     * @brief 校验目标数据是否在数据权限范围内，越界抛出403异常
     *
     * @param attr 请求属性，由 LoginCheckFilter 写入
     * @param code 功能代码，如 user:update
     * @param targetDeptId 目标数据所属部门id
     * @param targetUserId 目标数据所属用户id
     */
    drogon::Task<> require(const drogon::AttributesPtr &attr,
                           std::string_view code,
                           std::int32_t targetDeptId,
                           std::int32_t targetUserId) const;

  private:
    DeptCqrsRepoPtr deptCqrsRepo_{
        drogon::DrClassMap::getSingleInstance<DeptCqrsRepo>()};
};

using DataScopeResolverPtr = std::shared_ptr<DataScopeResolver>;
